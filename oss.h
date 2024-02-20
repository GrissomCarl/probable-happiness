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

char * cmd_options = "hn:s:t:i:";
const int p_table_size = 20;

struct PCB {
  int occupied;     // true or false
  pid_t pid;        // process id of this child
  int startSeconds; // time when forked
  int startNano;    // time when forked
}; 

typedef struct {
  /* data */
  unsigned proc;
  unsigned simul;
  unsigned limit;
  unsigned launchInt;
} Run_Options;

void print_pcb();
void print_status();
void increment_clock(SysClock * clock);
void print_usage(const char* name);
int assign_parameter(char* s, int *set);

int getoptions(int argc,char *const argv[], char * cmd_options, Run_Options * params);

#endif


