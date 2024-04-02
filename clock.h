/*
  Author:	Carl Grissom
  Date:	02/27/2024
  Filename:	clock.h

  Description: clock functions 

*/

#ifndef CLOCK_H
#define CLOCK_H

#include <math.h>
#include <limits.h>

#define HALF_BILL   500000000u
#define BILLION    1000000000ull
#define MILLION       1000000u

#define CLOCK_INC    10000000u

#define SPIN_TIME         100u
#define GENERATION_TIME 20000u
#define DISPATCH_TIME   30000u
#define UNBLOCK_TIME   100000u

typedef struct  {
  unsigned sec;
  unsigned nano;
} SysClock;


SysClock copy_clock(SysClock * sysClock);
SysClock add_time(SysClock start, SysClock run);
SysClock add_nano_seconds(SysClock time, int nano);

void set_clock(SysClock *clock, unsigned seconds, unsigned long nano);
void increment_time(SysClock *sysClock, unsigned nano_inc, unsigned sec_inc);
int a_greaterThanEqual_b(SysClock a, SysClock b);
unsigned long long time_diff_nano(SysClock a, SysClock b);
unsigned long long convert_to_nano(SysClock time);

#endif