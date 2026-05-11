// Purpose: SImulates a patient recieving treatment
// Compile: gcc -Wall -o patient_simulator.c -lpthread

#include<stdio.h>
#include<stdlib.h>
#include<unistd.h>
#include<fcntl.h>
#include<time.h>


int main(int argc,char *argv[]){
if(argc<5){
return 1;
}
char *patient_name = argv[1];
int p_id = atoi(argv[2]);
int triage = atoi(argv[3]);
int part_id = atoi(argv[4]);

printf("[PATIENT_SIM %s / %d] Entered Ward Partition %d.\n", patient_name, p_id, part_id);

// 2a treatment time
//xor with pid to get random no.
srand(time(NULL)^getpid());
int duration = (rand() % 5)+5;
sleep(duration);


// 2b notify admission via FIFO
int fd =open("/tmp/discharge_fifo",O_WRONLY);
if(fd!= -1){
write(fd,&p_id,sizeof(int));
close(fd);
}


printf("[PATIENT_SIM %s / %d] Treatment complete.(Triage: %d).  Leaving Partition %d. \n",patient_name,p_id,triage,part_id);


return 0;
}


