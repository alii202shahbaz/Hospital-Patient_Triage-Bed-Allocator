// Purpose: SImulates a patient recieving treatment
// Compile: gcc -Wall -o patient_simulator.c -lpthread

#include<stdio.h>
#include<stdlib.h>
#include<unistd.h>
#include<fcntl.h>
#include<time.h>


int main(int argc,char *argv[]){
if(argc<4){
return 1;
}
int p_id = atoi(argv[1]);
int triage = atoi(argv[2]);
int part_id = atoi(argv[3]);

printf("[PATIENT_SIM %d] Entered Ward Partition %d.\n", p_id, part_id);

// 2a treatment time
srand(time(NULL)^getpid());
int duration = (rand() % 5)+5;
sleep(duration);


// 2b notify admission via FIFO
int fd =open("/tmp/discharge_fifo",O_WRONLY);
if(fd!= -1){
write(fd,&p_id,sizeof(int));
close(fd);
}


printf("[PATIENT_SIM %d] Treatment complete.(Triage: %d).  Leaving Partition %d. \n",p_id,triage,part_id);


return 0;
}


