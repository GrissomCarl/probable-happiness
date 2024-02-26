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


#define HALF_SEC_AP 500000000ull
#define SECOND_AP  1000000000ull
#define BILLION    1000000000ull
#define INC_CLOCK   250000000ul
#define MILLION 1000000u

// #define SECOND_AP   300000000ul
// #define HALF_SEC_AP 500000001ul

typedef struct  {
  unsigned int sec;
  unsigned long long nano;
} SysClock;

int attach_shm(int KEY, int size) {
  int shmid = shmget(KEY, sizeof(SysClock), 0777);
  if (-1 == shmid) {
    fprintf(stderr, "shmget failure\n");
    return EXIT_FAILURE;
  } 
  return shmid;
}

int create_shm(int KEY, int size) {
  
}


#endif