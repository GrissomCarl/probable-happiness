/*
  Author:	Carl Grissom
  Date:	02/27/2024
  Filename:	oss.h

  Description:

*/

#ifndef OSS_H
#define OSS_H


#include <errno.h>
#include <getopt.h>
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

#include "shared_mem.h"
#include "clock.h"

int RUN = 1; // loop control flag
const int RunT = 60; // timer interval
char * cmd_options = "hn:s:t:i:f:";
const int p_table_size = 20;

typedef struct {
  int occupied;     // true or false
  pid_t pid;        // process id of this child
  int startSeconds; // time when forked
  int startNano;    // time when forked
} PCB; 

typedef struct {
  unsigned proc;
  unsigned simul;
  unsigned limit;
  unsigned launchInt;
  char *logfile;
} Run_Options;

static void myhandler(int s);
static int setupinterrupt(void);
static int setupitimer(void);
void print_pcb(PCB *table, int tableSize);
void print_status(SysClock * clock, char *name);
void print_usage(const char* name);
int assign_parameter(char* s, int *set);
int get_options(int argc,char *const argv[], char * cmd_options, Run_Options * params);
long unsigned get_random(int min, long unsigned max);
int get_empty_process(int currentIndex, PCB *processTable, int tableSize);
int find_process_index(int pid, PCB *processTable, int tableSize);
int log_send_message(FILE* fd, int id, int pid, SysClock p_time, char *name);
int log_receive_message(FILE* fd, int id, int pid, SysClock p_time, char *name);
int log_termination(FILE* fd, int id, int pid, char *name);

#endif


