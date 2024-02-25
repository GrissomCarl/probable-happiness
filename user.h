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

#include "support.h"

void print_status(SysClock time, SysClock term);
void copy_clock(volatile SysClock * sysClock, SysClock * time);
void set_stop_time(SysClock start, SysClock run, SysClock *stop);
int check_command_args(int argc, char const *argv[], SysClock *clock);

#endif