/*
  Author:	Carl Grissom
  Date:	02/27/2024
  Filename:	clock.h

  Description: clock functions 

*/

#ifndef CLOCK_H
#define CLOCK_H

#include <math.h>

#define HALF_BILL 500000000ull
#define BILLION    1000000000ull
#define CLOCK_INC   250000000ul
#define MILLION       1000000u

typedef struct  {
  unsigned int sec;
  unsigned long long nano;
} SysClock;


SysClock copy_clock(SysClock * sysClock);
SysClock add_time(SysClock start, SysClock run);
SysClock add_nano_seconds(SysClock time, int nano);

void set_clock(SysClock *clock, unsigned seconds, unsigned long nano);
void increment_time(SysClock *sysClock, unsigned nano_inc, unsigned sec_inc);
int a_greaterThanEqual_b(SysClock a, SysClock b);
int time_diff_nano(SysClock a, SysClock b);

#endif