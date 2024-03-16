/*
  Author:	Carl Grissom
  Date:	03/13/2024
  Filename:	random_num.c

  Description:

*/

#include "random_num.h"

unsigned get_random(int min, unsigned max)
{
  // returns a random number between min and max
  unsigned randValue = rand();
  return ((randValue % max) + min);
}
