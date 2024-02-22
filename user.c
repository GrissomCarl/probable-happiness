/*
  Author: Carl Grissom
  Date: 02/12/2024
  Filename: user.c

  Description: CMP SCI 4760 project 2

  This program takes "seconds" ("s") and nano "seconds" ("ns") as input 
  then checks shared memory for current or start "s" and "ns", then loops until 
  current = start + input outputting status every "second".

  Example call:

  ./worker 5 500000

  Example output: 

worker pid:xx PPID:xx SYSClocks:xx SYSClockNano:xx TermTimeS:xx TermTimeNano:xx
--Just Starting

worker pid:xx PPID:xx SYSClocks:xx SYSClockNano:xx TermTimeS:xx TermTimeNano:xx
--X seconds have passed

worker pid:xx PPID:xx SYSClocks:xx SYSClockNano:xx TermTimeS:xx TermTimeNano:xx
--Terminating

*/

#include "user.h"

volatile int RUN = 1;

// SIG handler
static void myhandler(int s) {
    // handler will end loop
		int errsave;
		errsave = errno;
		RUN = 0;
		errno = errsave;
}

static int setupinterrupt(void) { /* set up myhandler for SIGPROF */
		struct sigaction act;
		act.sa_handler = myhandler;
		act.sa_flags = 0;
		return (sigemptyset(&act.sa_mask) || sigaction(SIGTERM, &act, NULL));
}

int main(int argc, char const *argv[]) {

  SysClock runTime; 
  SysClock startTime;
  SysClock stopTime;

  // set up interrupt signals 
  if (-1 == setupinterrupt()) {
    perror("Failed to setup handler for SIGPROF");
    return EXIT_FAILURE;
  }

  if (EXIT_FAILURE == check_command_args(argc, argv, &runTime)) {
    return EXIT_FAILURE;
  }

  // connect to shm
  int shmid = attach_shm(SHMKEY, sizeof(SysClock));
  if (EXIT_FAILURE == shmid) {
    return EXIT_FAILURE;
  } 
  
  // attach shm
  SysClock * sysClock = (SysClock *) (shmat(shmid, 0, 0));
  
  // set start time and stop times
  copy_clock(sysClock, &startTime);  
  set_stop_time(startTime, runTime, &stopTime);
  
  unsigned prev_sec = startTime.sec;
  print_status(startTime, stopTime);
  printf("--Just Starting\n"); 
  SysClock currentTime;
  // loop checking clock in shm
  while(RUN){ 
    copy_clock(sysClock, &currentTime);
    // if sec change print status
    if (prev_sec != currentTime.sec) {
      prev_sec = currentTime.sec;
      print_status(currentTime, stopTime);
      int time_passed = currentTime.sec - startTime.sec;
      printf("--%u seconds have passed since starting\n", time_passed);
    }

    if (((currentTime.sec == stopTime.sec) && \
        (currentTime.nano >= stopTime.nano)) || \
        (currentTime.sec >= stopTime.sec)){
      
      break;
    }

  }
  print_status(currentTime, stopTime);
  printf("--terminating\n");
  
  shmdt(sysClock);
  
  return 0;

}

void print_status(SysClock time, SysClock term) {
  
  printf("WORKER PID: %d PPID: %d ", getpid(), getppid()); 
  printf("SysClockS: %u SysClockNano: %llu ", time.sec, time.nano); 
  printf("TermTimeS: %u TermTimeNano: %llu\n", term.sec, term.nano);

}

void copy_clock(volatile SysClock * sysClock, SysClock * time) {
  time->nano = sysClock->nano;
  time->sec = sysClock->sec;
}

void set_stop_time(SysClock start, SysClock run, SysClock *stop) {
  stop->nano = (start.nano + run.nano) % BILLION;
  stop->sec = (start.sec + run.sec) + ((start.nano + run.nano) / BILLION);
} 

int check_command_args(int argc, char const *argv[], SysClock *clock) {
  
  if (3 != argc) {
    // error invalid number of arguments
    fprintf(stderr, "%s %s ","invalid number of args:", argv[0]);
    fprintf(stderr, "%s", "... exiting\n");
    return EXIT_FAILURE;
  }

  if (!(sscanf(argv[1], "%u", &clock->sec))) {
    fprintf(stderr, "%s", "failed to stop seconds\n");
    return EXIT_FAILURE;
  }
  
  if (!(sscanf(argv[2], "%lld", &clock->nano))) {
    fprintf(stderr, "%s", "failed to stop nanoseconds\n");
    return EXIT_FAILURE;
  }

  return EXIT_SUCCESS;
  
}