/*
  Author: Carl Grissom
  Date: 02/20/2024
  Filename: user.h

  Description: CMP SCI 4760 project 2
  header file for user.c
  
*/

#ifndef USER_H
#define USER_H

#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include "shared_mem.h"
#include "clock.h"
#include "random_num.h"

#define chance_to_term 1
#define chance_to_block 10

int min_run = 1;

void print_status(SysClock time, SysClock term);
int get_command_args(int argc, char const *argv[], SysClock *clock);
static void myhandler(int s);
static int setupinterrupt(void);

int i_am_terminating();
int i_am_blocked();
int time_used(int timeSlice);

#endif