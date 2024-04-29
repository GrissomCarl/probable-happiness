/*
  Author:	Carl Grissom
  Date:	04/04/2024
  Filename:	my_timer.c

  Description: implementation of my_timer

*/

#include "my_timer.h"

My_Timer copy_timer(My_Timer copy)
{
  return copy;
}

void increment_timer(My_Timer *a, int inc) {
  int perviousNano = a->nano;
  a->nano = ((a->nano + inc)%BILLION);
  if (a->nano < perviousNano)
  { // clock rolled over during increment
    // increase seconds
    a->sec += 1;
  } 
}

My_Timer nanoseconds_to_timer(unsigned long long a)
{
  My_Timer temp;
  temp.sec = (a / BILLION);
  temp.nano = (a % BILLION);
  return temp;
}

void set_timer(My_Timer *a, unsigned s, unsigned ns)
{
  a->sec = s;
  a->nano = ns;
}

void add_seconds(My_Timer *a, unsigned s)
{
  a->sec += s;
}

void add_nanoseconds(My_Timer *a, unsigned long ns)
{
  unsigned long long aNano = timer_in_nanoseconds(*a);
  aNano += ns;
  *a = nanoseconds_to_timer(aNano);
}

My_Timer add_two_timers(My_Timer a, My_Timer b)
{
  unsigned long long aNano = timer_in_nanoseconds(a);
  unsigned long long bNano = timer_in_nanoseconds(b);
  unsigned long long totalNano = aNano + bNano;

  return nanoseconds_to_timer(totalNano);
}

unsigned long long timer_diff_in_nano(My_Timer a, My_Timer b)
{
  unsigned long long diffInNano = 0;
  unsigned long long aNano = timer_in_nanoseconds(a);
  unsigned long long bNano = timer_in_nanoseconds(b);
  if (aNano > bNano)
  {
    diffInNano = aNano - bNano;
  }
  else
  {
    diffInNano = bNano - aNano;
  }
  return diffInNano;
}

unsigned long long timer_in_nanoseconds(My_Timer a)
{
  return ((a.sec * BILLION) + a.nano);
}

int ta_greater_than_equal_tb(My_Timer a, My_Timer b)
{
  int aGTEb = 0;
  unsigned long long aNano = timer_in_nanoseconds(a);
  unsigned long long bNano = timer_in_nanoseconds(b);
  if (aNano >= bNano)
  {
    aGTEb = 1;
  }
  return aGTEb;
}
