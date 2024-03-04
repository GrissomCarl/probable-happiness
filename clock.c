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

void increment_clock(SysClock *clock, const int INCREMENT, int num_proc){
    // i am not sure if this should be handled here or in calling function
    if (0 >= num_proc) {num_proc = 1;}
    long unsigned past_nano = clock->nano;
    clock->nano = ((past_nano += (INCREMENT / num_proc)) % BILLION);
    if (clock->nano < past_nano) { // clock rolled over 
      clock->sec += 1;
    }
    
}

void set_clock(SysClock *clock, unsigned seconds, unsigned long nano)
{
  clock->sec = seconds;
  clock->nano = nano;
}