/*
  Author:	Carl Grissom
  Date:	02/27/2024
  Filename:	shared_mem.h

  Description:

*/



#ifndef SHARED_MEM_H
#define SHARED_MEM_H

#include <stdio.h>
#include <stdlib.h>
#include <sys/shm.h>
#include <unistd.h>

#define SHMKEY 100145

int attach_shm(int KEY, int size);
int create_shm(int KEY, int size);


#endif