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
#include <time.h>
#include <unistd.h>

#include "support.h"


int RUN = 1; // loop control flag
const int RunT = 60; // timer interval

char * cmd_options = "hn:s:t:i:";
const int p_table_size = 20;

typedef struct {
  int occupied;     // true or false
  pid_t pid;        // process id of this child
  int startSeconds; // time when forked
  int startNano;    // time when forked
} PCB; 

typedef struct {
  /* data */
  unsigned proc;
  unsigned simul;
  unsigned limit;
  unsigned launchInt;
} Run_Options;

void print_pcb(PCB *table, int tableSize);
void print_status(SysClock * clock, char *name);
void print_usage(const char* name);
int assign_parameter(char* s, int *set);

int getoptions(int argc,char *const argv[], char * cmd_options, Run_Options * params);

long unsigned getRandom(int min, long unsigned max);

int getEmptyProcess(int currentIndex, PCB *processTable, int tableSize);
int findProcessIndex(int pid, PCB *processTable, int tableSize);

#endif


