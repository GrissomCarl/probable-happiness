/*
  Author:	Carl Grissom
  Date:	02/27/2024
  Filename:	clock.c

  Description:

*/

#include "clock.h"

SysClock copy_clock(SysClock * clock) {
  SysClock time;
  time.nano = clock->nano;
  time.sec = clock->sec;
  return time;
}

SysClock set_stop_time(SysClock start, SysClock run) {
  SysClock stop;
  stop.nano = (start.nano + run.nano) % BILLION;
  stop.sec = (start.sec + run.sec) + ((start.nano + run.nano) / BILLION);
  return stop;
} 

void increment_clock(SysClock *clock, int increment, int num_proc){
    // increment - number of nano seconds to increment clock by
    // minimum clock increment 1 nano second
    if (0 >= num_proc) {num_proc = 1;}
    if ((0 >= increment) || (increment < num_proc)) {increment = num_proc;}
    long unsigned past_nano = clock->nano;
    clock->nano = ((past_nano += (increment / num_proc)) % BILLION);
    if (clock->nano < past_nano) { // clock rolled over 
      clock->sec += 1;
    }
    
}

void set_clock(SysClock *clock, unsigned seconds, unsigned long nano)
{
  clock->sec = seconds;
  clock->nano = nano;
}