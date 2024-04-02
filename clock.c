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

SysClock add_time(SysClock start, SysClock run) {
  SysClock stop;
  stop.nano = (start.nano + run.nano) % BILLION;
  stop.sec = (start.sec + run.sec) + ((start.nano + run.nano) / BILLION);
  return stop;
} 

void increment_time(SysClock *clock, unsigned nano_inc, unsigned sec_inc){
    // nano_increment - number of nano seconds to increment clock by
    unsigned past_nano = clock->nano;
    clock->nano = ((past_nano + nano_inc) % BILLION);
    if (clock->nano < past_nano) { // clock rolled over 
      clock->sec += 1;
    }
    clock->sec += sec_inc;
}

void set_clock(SysClock *clock, unsigned seconds, unsigned long nano)
{
  clock->sec = seconds;
  clock->nano = nano;
}

int a_greaterThanEqual_b(SysClock a, SysClock b) {
  //return 1 if a is greater than or equal to b
  return (((a.sec == b.sec) && (a.nano >= b.nano)) || (a.sec > b.sec)); 
}

unsigned long long time_diff_nano(SysClock a, SysClock b){
  int sec = a.sec - b.sec;
  int nano = a.nano - b.nano;
  if (0 > sec) {
    sec = -sec;
  }
  if (0 > nano) {
    nano *= -nano;
  } 
  return ((sec * BILLION) + nano);
}

unsigned long long convert_to_nano(SysClock time)
{
  unsigned long long nano = ((time.sec * BILLION) + time.nano);
  return nano;
}

SysClock add_nano_seconds(SysClock time, int totalNano){
  int sec = totalNano / BILLION;
  int nano = totalNano % BILLION;
  increment_time(&time, nano, sec);
  return time;
}