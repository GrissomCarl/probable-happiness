/*
  Author:	Carl Grissom
  Date:	02/27/2024
  Filename:	shared_mem.c

  Description:

*/

#include "shared_mem.h"

int attach_shm(int KEY, int size) {
  int shmid = shmget(KEY, size, 0777);
  if (-1 == shmid) {
    fprintf(stderr, "shmget failure\n");
    return EXIT_FAILURE;
  } 
  return shmid;
}

int create_shm(int KEY, int size) {
  int shmid = shmget(KEY, size, 0777 | IPC_CREAT);
  if (-1 == shmid) {
    fprintf(stderr, "shmget failure");
    return EXIT_FAILURE;
  }
  return shmid; 
}