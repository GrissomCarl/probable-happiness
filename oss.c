/*
  Author: Carl Grissom
  Date: 02/12/2024
  Filename: oss.c

  Description: CMP SCI 4760 project 2

  Creates and manages -s simultaneous executions of the user process until all 
  -n process have been completed. management process will start processes with
  time between 1 and -t, with no less than -i "nano seconds" between launching 
  a child process. 
  Every half "second" management process will output status including process 
  table.

  Program should terminate after 60 seconds and catch cntrl-c freeing shared 
  memory and terminating all children.

  Example Status: 

  OSS PID: xx SysClocks: X SysClockNano: xx
  Process Table:
  Entry Occupied PID StartS StartN
    x      x       x     x     x
    x      x       x     x     x
    x      x       x     x     x
    ...
*/

#include "oss.h"

#define RUN 1000000000ull

// TODO signal handler for SIGINT
//   needs to kill all children and 
//   handle shmem 

// TODO signal handler for timing
//   needs to kill all children and 
//   handle shmem 

// TODO getopt

// TODO usage

// TODO print_status



int main(int argc, char const *argv[])
{
  struct PCB processTable[p_table_size];

  // getopt
  // parameters check 

  // create shared memory
  int shmid = shmget(SHMKEY, sizeof(SysClock), 0777 | IPC_CREAT);
  if (-1 == shmid) {
    fprintf(stderr, "shmget failure");
    return EXIT_FAILURE;
  }  
  SysClock * mainClock = (SysClock *) (shmat(shmid, 0, 0));
  mainClock->sec = 0;
  mainClock->nano = 0;

  pid_t pid = fork();
  if (0 != pid) {
    printf("run: %lld\n", RUN);
    printf("pid: %d\tppid: %d\n", getpid(), getppid());
    unsigned long long i = 0;
    while (1) {
      i += 1;
      mainClock->nano = (mainClock->nano + 1) % 250000000;
      if (0 == mainClock->nano) {
        mainClock->sec += 1;
      }
      //if (0 == mainClock->nano % 2500000) {
       //printf("iter: %lld \nSysClock: %d:%ld\n", i, mainClock->sec, mainClock->nano);
      //}
      if (RUN == i) {
        break;
      }
    }  
  } else {
    while (1) {
      if (0 == (mainClock->nano % 50000000)) {
        printf("SysClock: %d:%ld\n", mainClock->sec, mainClock->nano);
      }
      if (mainClock->sec == 4) {
        break;
      }
    }
  }
  
  while(wait(NULL)>0){;};
  
  printf("SysClock: %d:%ld\n", mainClock->sec, mainClock->nano);

  shmdt(mainClock);
  shmctl(shmid, IPC_RMID, NULL);
  
  return 0;
}
