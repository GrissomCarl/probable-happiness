/*
  Author:	Carl Grissom
  Date:	04/03/2024
  Filename:	user_process.h

  Description: declarations for user process

*/

#ifndef USER_PROCESS_H
#define USER_PROCESS_H

#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <sys/time.h>
#include <sys/wait.h>
#include <unistd.h>

#include "my_timer.h"
#include "shared_mem.h"
#include "random_num.h"
#include "resources.h"

static int interrupted = 0;

static const unsigned termCheckIncrement = 250000000;
static const unsigned bound = 10000000;
static const int requestChance = 70;
static const int terminateChance = 7;

static int user_process_setup_interrupt(void);
static void my_handler(int s);
int request_random_resource(Allocation_Table, Allocation_Table);
int release_random_resource(Allocation_Table);


#endif