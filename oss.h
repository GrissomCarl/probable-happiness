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
#include <unistd.h>

#include "clock.h"
#include "shared_mem.h"
#include "process_table.h"

int interrupted = 0; // set to 1 if the program times out or catches SIGINT
const int RunT = 60; // timer interval
char *cmd_options = "hn:s:t:i:f:";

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

int assign_parameter(char *s, int *set);
int get_options(int argc, char *const argv[], char *cmd_options, Run_Options *params);
void print_usage(const char *name);

int log_send_message(FILE *fd, int id, int pid, SysClock p_time, char *name);
int log_receive_message(FILE *fd, int id, int pid, SysClock p_time, char *name);
int log_termination(FILE *fd, int id, int pid, char *name);

void log_send_messages(FILE *fd, int id, int pid, SysClock clock, char *name);
void log_receive_messages(FILE *fd, int id, int pid, SysClock clock, char *name);
void log_termination_messages(FILE *fd, int id, int pid, char *name);

void print_status(FILE* fd, SysClock clock, char *name);
void update_status(FILE* fd, PCB table[], SysClock clock, char *name, int tableSize);

#endif
