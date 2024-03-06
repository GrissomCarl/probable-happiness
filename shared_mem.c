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
    perror("shmget failed to attach shared memory");
    return EXIT_FAILURE;
  } 
  return shmid;
}

int create_shm(int KEY, int size) {
  int shmid = shmget(KEY, size, 0777 | IPC_CREAT);
  if (-1 == shmid) {
    perror("shmget failed to create shared memory");
    return EXIT_FAILURE;
  }
  return shmid; 
}


key_t get_message_queue_key(char *file_path) {
  key_t key = ftok(file_path, 1);
  if (-1 == key) {
    perror("failed to get message queue key");
    return EXIT_FAILURE;
  }
  return key;
}

int create_message_queue(key_t key) {
  int msqid = msgget(key, MESSAGE_PERMS | IPC_CREAT);
  if (-1 == msqid) {
    perror("failed to create message queue");
    return EXIT_FAILURE;
  }
  return msqid;
}

int attach_message_queue(key_t key) {
  int msqid = msgget(key, MESSAGE_PERMS);
  if (-1 == msqid) {
    perror("failed to attach message queue");
    return EXIT_FAILURE;
  }
  return msqid;
}

int send_message(int msqid, Msg_Buffer *buffer) {
  size_t size = sizeof(Msg_Buffer)-sizeof(long);
  return msgsnd(msqid, buffer, size, 0);
}

/*
int receive_message(int msqid, Msg_Buffer *buffer) {
  // function does not work as expected, and is not used.
  int rcv = msgrcv(msqid, &buffer, sizeof(Msg_Buffer), getpid(), 0);
  return rcv;
}
*/
