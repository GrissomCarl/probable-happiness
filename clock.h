/*
  Author:	Carl Grissom
  Date:	02/27/2024
  Filename:	clock.h

  Description: clock functions 

*/

#ifndef CLOCK_H
#define CLOCK_H

#define HALF_SEC_AP 500000000ull
#define SECOND_AP  1000000000ull
#define BILLION    1000000000ull
#define INC_CLOCK   250000000ul
#define MILLION       1000000u

typedef struct  {
  unsigned int sec;
  unsigned long long nano;
} SysClock;


SysClock copy_clock(SysClock * sysClock);
SysClock set_stop_time(SysClock start, SysClock run);
void set_clock(SysClock *clock, unsigned seconds, unsigned long nano);
void increment_clock(SysClock *sysClock, const int INCREMENT, int num_proc);

#endif