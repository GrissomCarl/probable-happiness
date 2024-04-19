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
#include <sys/msg.h>
#include <sys/ipc.h>
#include <unistd.h>

#define CLKSHMKEY 101979
#define RESSHMKEY 197901
#define MEMORY_PERMS  0744
#define MESSAGE_PERMS 0644

typedef struct {
  long mtype;
  int message;
} Msg_Buffer;

int attach_shm(int KEY, int size);
int create_shm(int KEY, int size);
key_t get_message_queue_key(char *file_path);
int create_message_queue(key_t key);
int attach_message_queue(key_t key);
int send_message(int msqid, Msg_Buffer *buffer);
//int receive_message(int msqid, Msg_Buffer * buffer);
  

#endif