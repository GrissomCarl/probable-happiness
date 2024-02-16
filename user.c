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


#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>


// TODO parse command line args
// TODO connect shmem
// TODO access shmem

// TODO disconnect shmem

void print_status() {
  
  unsigned int SCS = 0, TS = 0, RT = 0, ET = 0;
  unsigned long int SCN = 0, TN = 0;

  printf("WORKER PID: %d PPID: %d ", getpid(), getppid()); 
  printf("SysClockS: %d SysClockNano: %ld ", SCS, SCN); 
  printf("TermTimeS: %d TermTimeNano: %ld\n", TS, TN);
  printf("--%d seconds have passed since starting\n", ET);

}

void read_shared_mem() {

}

int main(int argc, char const *argv[]) {



  /* code */
  return 0;

}
