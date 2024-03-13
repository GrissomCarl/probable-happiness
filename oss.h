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

#include "clock.h"
#include "shared_mem.h"

int RUN = 1;         // loop control flag
const int RunT = 60; // timer interval
char *cmd_options = "hn:s:t:i:f:";
const int p_table_size = 20;

typedef struct
{
  int occupied;     // true or false
  pid_t pid;        // process id of this child
  int startSeconds; // time when forked
  int startNano;    // time when forked
  int blocked;      // is process blocked
  int eventBlockedUntilSec;   // sec process will unblock
  int eventBlockedUntilNano;  // nano sec process wil unblock
} PCB;

typedef struct
{
  unsigned proc;
  unsigned simul;
  unsigned limit;
  unsigned launchInt;
  char logfile[101];
} Run_Options;


static void myhandler(int s);
static int setupinterrupt(void);
static int setupitimer(void);

unsigned get_random(int min, unsigned max);

int assign_parameter(char *s, int *set);
int get_options(int argc, char *const argv[], char *cmd_options, Run_Options *params);
void print_usage(const char *name);

void initialize_process_table(PCB *processTable, int p_table_size);
void add_process_to_table(PCB *processTable, int index, pid_t pid, SysClock time);
void remove_process_from_table(PCB *processTable, int index);
void block_process_in_table(PCB *processTable, int index, pid_t pid, SysClock time);
int get_empty_process(int currentIndex, PCB *processTable, int tableSize);
int get_next_running_process(int currentIndex, PCB processTable[], int tableSize);
int find_process_index(int pid, PCB *processTable, int tableSize);


int log_send_message(FILE *fd, int id, int pid, SysClock p_time, char *name);
int log_receive_message(FILE *fd, int id, int pid, SysClock p_time, char *name);
int log_termination(FILE *fd, int id, int pid, char *name);
void log_send_messages(FILE *fd, int id, int pid, SysClock clock, char *name);
void log_receive_messages(FILE *fd, int id, int pid, SysClock clock, char *name);
void log_termination_messages(FILE *fd, int id, int pid, char *name);
void print_pcb(FILE* fd, PCB table[], int tableSize);
void print_status(FILE* fd, SysClock clock, char *name);
void update_status(FILE* fd, PCB table[], SysClock clock, char *name, int tableSize);

#endif
