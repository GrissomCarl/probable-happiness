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
#include "support.h"


// TODO signal handler for SIGINT
//   needs to kill all children and 
//   handle shmem 

// TODO signal handler for timing
//   needs to kill all children and 
//   handle shmem 
static void myhandler(int s) {
		char aster = '*';
		int errsave;
		errsave = errno;
		write(STDERR_FILENO, &aster, 1);
		errno = errsave;
}
static int setupinterrupt(void) { /* set up myhandler for SIGPROF */
		struct sigaction act;
		act.sa_handler = myhandler;
		act.sa_flags = 0;
		return (sigemptyset(&act.sa_mask) || sigaction(SIGPROF, &act, NULL));
}
static int setupitimer(void) { /* set ITIMER_PROF for 2-second intervals */
		struct itimerval value;
		value.it_interval.tv_sec = 60;
		value.it_interval.tv_usec = 0;
		value.it_value = value.it_interval;
		return (setitimer(ITIMER_PROF, &value, NULL));
}




// TODO getopt

// TODO usage

// TODO print_status



int main(int argc, char const *argv[])
{
  if (setupinterrupt() == -1) {
		perror("Failed to set up handler for SIGPROF");
		return 1;
	}
	if (setupitimer() == -1) {
		perror("Failed to set up the ITIMER_PROF interval timer");
		return 1;
	}

  // getopt
  // parameters check 


  struct PCB processTable[p_table_size];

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
        printf("SysClock: %u:%llu\n", mainClock->sec, mainClock->nano);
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
