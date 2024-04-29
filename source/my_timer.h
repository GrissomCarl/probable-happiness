/*
  Author:	Carl Grissom
  Date:	04/04/2024
  Filename:	my_timer.h

  Description: declarations for my timer, this replaces "clock.c/h".

*/

#ifndef MY_TIMER_H
#define MY_TIMER_H

#include <limits.h>

#define BILLION       1000000000ull
#define HALF_BILLION   500000000ull
#define MILLION          1000000ull



typedef struct {
  unsigned sec;
  unsigned nano;
} My_Timer;

void increment_timer(My_Timer *, int);

void set_timer(My_Timer *, unsigned, unsigned);
void add_seconds(My_Timer *, unsigned);
void add_nanoseconds(My_Timer *, unsigned long);

unsigned long long timer_diff_in_nano(My_Timer, My_Timer);
unsigned long long timer_in_nanoseconds(My_Timer);

int ta_greater_than_equal_tb(My_Timer, My_Timer);

My_Timer nanoseconds_to_timer(unsigned long long);
My_Timer copy_timer(My_Timer);
My_Timer add_two_timers(My_Timer , My_Timer );

#endif