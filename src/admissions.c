
// File: admissions.c
// Purpose: CentraL admissions manager, process spawning,IPC, thread pool
//          scheduling and bed allocation
// Compile: gcc -Wall -o admissions admissions.c -lpthread

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <sys/shm.h>
#include <sys/wait.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>  //for O_RDONLY etc
#include <string.h>
#include <time.h>
#include <pthread.h>
#include <semaphore.h>

#define MAX_PARTITIONS 20
#define SHM_KEY 12345
#define FIFO_PATH "/tmp/discharge_fifo"
#define ARRIVAL_FIFO "/tmp/arrival_fifo"
FILE *log_file;
// structures
typedef struct {
int patient_id;
char name[64];
int age;
int severity;
int priority;
int care_units;
time_t arrival_time;
}PatientRecord;

typedef struct {
int partition_id;
int start_unit;
int size;
int is_free;
int patient_id;
char bed_type[16]; // ICU,GENERAL,ISOLATION
} BedPartition;

BedPartition *ward;
PatientRecord waiting_room[100];
int queue_size=0;

// Phase 3..mutex,condition var and semaphore
pthread_mutex_t ward_lock = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t bed_freed= PTHREAD_COND_INITIALIZER;
sem_t icu_limit;
 
// GANTT Chart Logging
void log_event(int p_id,int b_id,char* status){
time_t now =time(NULL);
char *t_str=ctime(&now);
t_str[strlen(t_str)-1]='\0';//remove newline

//write
fprintf(log_file,"[%s] | Patient: %d | Bed: %d | Action: %s\n",t_str,p_id,b_id,status);
fflush(log_file);//immediate write
}

// 2c Priority queue
void enqueue(PatientRecord p){
waiting_room[queue_size++] = p;
for(int i=0;i< queue_size-1;i++){
    for(int j=0;j<queue_size-i-1;j++)
{
//sorting
    if(waiting_room[j].priority>waiting_room[j+1].priority){
     PatientRecord temp = waiting_room[j];
         waiting_room[j] = waiting_room[j+1];
         waiting_room[j+1] = temp;
}
}
}
}

volatile sig_atomic_t keep_running = 1;
// keep_running is a flag to control the main loop
// volatile tells that its value can be changed at any step
// sig_atomic_t tells that operations to this variable are atomic

// this func works when SIGTERM signal is recieved to stop program
void handle_sigterm(int signum)
{
printf("[ADMISSIONS %d] SIGTERM recieved. Initiating graceful shutdown...\n",getpid());

keep_running=0;
}
//handle zombie
void handle_sigchld(int sig){
//clean all finishes child
while (waitpid(-1,NULL,WNOHANG)>0);
}


// phase 4,,best fit allocation
int find_best_fit(int units,char* type){
int best_idx=-1;
int min_waste=999;
for(int i=0;i<MAX_PARTITIONS;i++)
{
if(ward[i].is_free && strcmp(ward[i].bed_type,type)==0){
if(ward[i].size>=units){
int waste=ward[i].size-units;
if(waste<min_waste){
min_waste=waste;
best_idx=i;
}
}
}
}
return best_idx;

}

// phase 4 memory coalescing(merging beds)
void coalesce(){
for(int i=0;i<MAX_PARTITIONS-1;i++){
if(ward[i].is_free && ward[i+1].is_free &&strcmp(ward[i].bed_type,ward[i+1].bed_type)==0){
ward[i].size+=ward[i+1].size;
ward[i+1].is_free=0;
ward[i+1].partition_id=-1;
}
}
}

// phase 3 nurse pool
void* nurse_thread(void* arg){
while(keep_running){
int fd= open(FIFO_PATH,O_RDONLY);
int discharged_id;
if(read(fd,&discharged_id,sizeof(int))>0){
pthread_mutex_lock(&ward_lock);

for(int i=0;i<MAX_PARTITIONS;i++){
if(ward[i].patient_id ==discharged_id){
ward[i].is_free=1;
ward[i].patient_id=-1;

log_event(discharged_id,i,"DISCHARGED");
if(strcmp(ward[i].bed_type,"ICU")==0)
{
sem_post(&icu_limit);
}
coalesce();
pthread_cond_broadcast(&bed_freed);//wake up waiting patient
break;
}
}
pthread_mutex_unlock(&ward_lock);
}
close(fd);
}
return NULL;
}


int main(){
int mode_choice=0;

// register handle_sigterm  func work when SIGTERM occurs
signal(SIGTERM, handle_sigterm);
signal(SIGCHLD, handle_sigchld);
srand(time(NULL));


log_file=fopen("schedule_log.txt","w");
sem_init(&icu_limit,0,4);
 //2b; shared memory setup
int shmid = shmget(SHM_KEY, sizeof(BedPartition)* MAX_PARTITIONS,IPC_CREAT | 0666);
//shmget(key,size,flag)
if(shmid<0){ perror("shmget"); exit(1);}

// shmat ,,attach the memory to process to allow it to access like array
ward = (BedPartition *)shmat(shmid,NULL,0);

// initialize ward partitions
for(int i=0;i<MAX_PARTITIONS;i++){
ward[i].partition_id=i;
ward[i].is_free=1;
ward[i].patient_id=-1;
if(i<4){
strcpy(ward[i].bed_type,"ICU");
ward[i].size=3;
}
else if(i<8){
strcpy(ward[i].bed_type,"ISOLATION");
ward[i].size=2;}
else{
strcpy(ward[i].bed_type, "GENERAL");
ward[i].size = 1;
}
}
//start nurse thread
pthread_t n_tid;
pthread_create(&n_tid,NULL,nurse_thread,NULL);
printf("[SYSTEM] Hospital Online. Logging to schedule_log.txt\n");

if(mode_choice==2){
printf("[SYSTEM] MANUAL mode active. Waiting for triage.sh input...\n");
}
while(keep_running){
mode_choice=0;
printf("========================================\n");
printf("   HOSPITAL ADMISSIONS SYSTEM MODES     \n");
printf("========================================\n");
printf("1. Simulation Mode (Automatic Patients)\n");
printf("2. Manual Mode (Wait for triage.sh)\n");
printf("3. Stress test\n");
printf("4. Exit\n");
printf("Enter choice (1-4): ");
scanf("%d", &mode_choice);
////Mode  1
if(mode_choice==1){
printf("[SYSTEM] Starting in AUTOMATIC mode...\n");
while(keep_running && mode_choice==1){
//2b,,ordinary pipe simulation
PatientRecord new_p;
new_p.patient_id=100+(rand()%900);
new_p.priority=(rand()%5)+1;
//priority 1-5
new_p.care_units =(new_p.priority<=2) ? 3 : 1;
new_p.arrival_time=time(NULL);

pthread_mutex_lock(&ward_lock);


char *target = (new_p.priority<=2) ? "ICU" : "GENERAL";
int b_idx=find_best_fit(new_p.care_units,target);

if(b_idx==-1){
log_event(new_p.patient_id,-1,"QUEUED (Hospital Full)");

enqueue(new_p);
}else{
//Admission
if(new_p.priority<=2){
sem_wait(&icu_limit);
}
ward[b_idx].is_free=0;
ward[b_idx].patient_id=new_p.patient_id;

log_event(new_p.patient_id,b_idx,"ADMITTED");


printf("[ADMISSIONS] NEW Patient %d arrived (Priority %d).\n",new_p.patient_id,new_p.priority);


// 2a ,,fork and exec
if(fork()==0){
char p_name[16],p_id[10],p_lvl[10],b_id[10];
snprintf(p_name, sizeof(p_name), "P%d", new_p.patient_id);
 sprintf(p_id, "%d", new_p.patient_id);
sprintf(p_lvl, "%d", new_p.priority);
sprintf(b_id, "%d", ward[b_idx].partition_id);
//sprint writes to file
                
execl("./patient_simulator", "./patient_simulator", p_name, p_id, p_lvl, b_id, NULL);
exit(0);
}
}
pthread_mutex_unlock(&ward_lock);
sleep(5);
}
}
else if(mode_choice==2)
{
printf("[SYSTEM] MANUAL mode active. Waiting(60 sec) for triage.sh input...\n");
sleep(60);
// --- MODE 2: MANUAL ARRIVAL (IPC Parsing) ---
int arrival_fd = open(ARRIVAL_FIFO, O_RDONLY );
if (arrival_fd != -1) {
char buffer[512] = {0};
if (read(arrival_fd, buffer, sizeof(buffer)) > 0) {
// Parsing the string from triage.sh: "NAME:Ali|AGE:22|SEVERITY:1|PRIORITY:5"
printf("\n[ADMISSIONS] Manual Data Received: %s\n", buffer);
                
PatientRecord mp;
mp.patient_id = 100 + (rand() % 800);

char *name_ptr = strstr(buffer, "NAME:");
if (name_ptr) {
char *name_end = strchr(name_ptr, '|');
int name_len = name_end ? (int)(name_end - (name_ptr + 5)) : (int)strlen(name_ptr + 5);
if (name_len >= (int)sizeof(mp.name)) name_len = (int)sizeof(mp.name) - 1;
strncpy(mp.name, name_ptr + 5, name_len);
mp.name[name_len] = '\0';
} else {
strcpy(mp.name, "Unknown");
}
                
// Find the "PRIORITY:" part of the string and convert to int
char *p_ptr = strstr(buffer, "PRIORITY:");
if(p_ptr) mp.priority = atoi(p_ptr + 9);
else mp.priority = 3; // Default if parsing fails

mp.care_units = (mp.priority <= 2) ? 3 : 1;

pthread_mutex_lock(&ward_lock);
char *target = (mp.priority <= 2) ? "ICU" : "GENERAL";
int b_idx = find_best_fit(mp.care_units, target);
                
if (b_idx != -1) {
  ward[b_idx].is_free = 0;
                    ward[b_idx].patient_id = mp.patient_id;
                    log_event(mp.patient_id, b_idx, "ADMITTED (MANUAL)");
                    
                    if (fork() == 0) {
                        char pid_s[10], prio_s[10], bed_s[10];
                        sprintf(pid_s, "%d", mp.patient_id);
                        sprintf(prio_s, "%d", mp.priority);
                        sprintf(bed_s, "%d", b_idx);
                        execl("./patient_simulator", "./patient_simulator", mp.name, pid_s, prio_s, bed_s, NULL);
                        exit(0);
                    }
                }
                pthread_mutex_unlock(&ward_lock);
            }
            close(arrival_fd);
            continue;
        }
}
else if(mode_choice==3){
printf("[SYSTEM] Starting STRESS TEST mode...\n");
system("./scripts/stress_test.sh");
continue;
}
else if(mode_choice==4){
printf("[SYSTEM] Exiting Hospital Admissions System...\n");
break;
}


//Discharge check
int fd= open(FIFO_PATH,O_RDONLY | O_NONBLOCK);
int discharged_id;
if(read(fd,&discharged_id,sizeof(int))>0){
for(int i=0;i<MAX_PARTITIONS;i++){
if(ward[i].patient_id==discharged_id){
ward[i].is_free=1;
ward[i].patient_id=-1;
printf("[ADMISSIONS] Bed %d freed from Patient %d.\n",i,discharged_id);
}
}
}
close(fd);

}
shmctl(shmid, IPC_RMID, NULL);
unlink(FIFO_PATH);
return 0;
}