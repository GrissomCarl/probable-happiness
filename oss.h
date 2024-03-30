/*
  Author:	Carl Grissom
  Date:	02/27/2024
  Filename:	oss.h

  Description:

*/

#ifndef OSS_H
#define OSS_H

//#include <errno.h>
#include <getopt.h>
#include <stdio.h>
#include <stdlib.h>

#include <sys/types.h>
#include <unistd.h>

#include "clock.h"
#include "shared_mem.h"
#include "process_table.h"


typedef struct
{
  unsigned proc;
  unsigned simul;
  unsigned limit;
  unsigned launchInt;
  char logfile[101];
} Run_Options;


int assign_parameter(char *s, int *set);
int get_options(int argc, char *const argv[], char *cmd_options, Run_Options *params);
void print_usage(const char *name);

#endif
