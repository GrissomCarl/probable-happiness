/*
  Author:	Carl Grissom
  Date:	02/27/2024
  Filename:	clock.c

  Description:

*/

#include "clock.h"

void copy_clock(volatile SysClock * sysClock, SysClock * time) {
  time->nano = sysClock->nano;
  time->sec = sysClock->sec;
}

void set_stop_time(SysClock start, SysClock run, SysClock *stop) {
  stop->nano = (start.nano + run.nano) % BILLION;
  stop->sec = (start.sec + run.sec) + ((start.nano + run.nano) / BILLION);
} 
