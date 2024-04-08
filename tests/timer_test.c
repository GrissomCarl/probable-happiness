/*
  Author:	Carl Grissom
  Date:	04/08/2024
  Filename:	timer_test.c

  Description: test file for My_Timer functions

*/

#include <stdio.h>

#include "../source/my_timer.h"

int main(int argc, char const *argv[])
{
  My_Timer test = {0};

  set_timer(&test, 5, 40000000);

  printf("set_timer ");
  if (test.sec == 5 && test.nano == 40000000) {
    printf(" pass\n");
  } else {
    printf("fail\n");
  }

  My_Timer add = add_two_timers(test, test);
  printf("add timer a to b ");
  if (add.sec == 10 && add.nano == 80000000) {
    printf(" pass\n");
  } else {
    printf("fail\n");
  }
  
  My_Timer copy = copy_timer(test);

  printf("copy timer ");
  if (copy.sec == test.sec && copy.nano == test.nano) {
    printf(" pass\n");
  } else {
    printf("fail\n");
  }

  My_Timer incTimer = {0};
  for (int i = 0; i <= BILLION; i++) {
    increment_timer(&incTimer);
  }
  printf("%u:%09u\n", incTimer.sec, incTimer.nano);

  return 0;
}
