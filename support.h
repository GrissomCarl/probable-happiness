/*
  Author: Carl Grissom
  Date: 02/16/2024
  Filename: support.h

  Description: support file for project 2.

*/



#ifndef SUPPORT_H
#define SUPPORT_H

#include <sys/shm.h>

#define SHMKEY 12345


#define BILLION 1000000000ull

typedef struct  {
  unsigned int sec;
  unsigned long long nano;
} SysClock ;


#endif