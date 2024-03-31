/*
  Author:	Carl Grissom
  Date:	03/16/2024
  Filename:	main.h

  Description: main function declarations for support functions 
  for project 4. oss.* has been separated as it seemed, as some
  functions groups belonged in their own files, and the size of 
  the file was becoming difficult to work with.  

*/



#ifndef MAIN_H
#define MAIN_H

#include <errno.h>
#include <math.h>
#include <signal.h>
#include <sys/time.h>
#include <sys/wait.h>
#include <stdlib.h>
#include <time.h>

#include "oss.h"
#include "random_num.h"
#include "log_messages.h"
#include "multi_level_feedback_queue.h"

int interrupted = 0; // set to 1 if the program times out or catches SIGINT
const int RunT = 60; // timer interval
char *cmd_options = "hn:s:t:i:f:";

static void myhandler(int s);
static int setupinterrupt(void);
static int setupitimer(void);

#endif