/*
  Author:	Carl Grissom
  Date:	04/03/2024
  Filename:	oss.h

  Description: declarations for simple operating systems.

*/

#ifndef OSS_H
#define OSS_H

#include <errno.h>
#include <getopt.h>
#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <sys/time.h>
#include <sys/wait.h>
#include <unistd.h>

#include "my_timer.h"
#include "shared_mem.h"
#include "resources.h"
#include "process_table.h"

char *programName;

static int interrupted = 0; // set to 1 if the program times out or catches SIGINT
static int ossRunTime = 5; // timer interval
static char *cmd_options = "hn:s:i:f:";

static unsigned numberOfProcesses = 0;
static unsigned numberOfSimultaneousProcesses = 0;
static unsigned launchInterval = 0;
static char logFile[100];

static int assign_parameter(char *s, int *set);
static int get_options(int, char **);
static void print_usage();

static int PTSize = 20;

static int oss_setup_interrupt(void);
static int setup_itimer(void);
static void my_handler(int s);
void deallocateProcessResources(Allocation_Table *, Allocation_Table *);

#endif