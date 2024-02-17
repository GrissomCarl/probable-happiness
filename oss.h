#ifndef OSS_H
#define OSS_H


#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/time.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include "support.h"


#define RUN 1llu

const int p_table_size = 20;

struct PCB {
  int occupied;     // true or false
  pid_t pid;        // process id of this child
  int startSeconds; // time when forked
  int startNano;    // time when forked
}; 


void print_pcb() {

}

void print_status() {
  printf("%s PID: %d SysClockS: %d SysClockNano: %ld\n", "test", getpid(), 0, 0l);
  printf("Process Table:\n");
  printf("Entry Occupied PID  StartS  StartN\n");
  for (int i = 0; i < p_table_size; i++) {
    print_pcb();
  }

}

void print_usage() {

}

void increment_clock(SysClock * clock) {
  // clock code from initial need to think about how this should work 
  printf("run: %lld\n", RUN);
  printf("pid: %d\tppid: %d\n", getpid(), getppid());
  unsigned long long i = 0;
  while (1) {
    i += 1;
    clock->nano = (clock->nano + 1) % 250000000;
    if (0 == clock->nano) {
      clock->sec += 1;
    }
    //if (0 == clock->nano % 2500000) {
     //printf("iter: %lld \nSysClock: %d:%ld\n", i, clock->sec, clock->nano);
    //}
    if (RUN == i) {
      break;
    }
  }
}


#endif


