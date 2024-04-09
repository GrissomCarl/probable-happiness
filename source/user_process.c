/*
  Author:	Carl Grissom
  Date:	04/03/2024
  Filename:	user_process.c

  Description: user process created by oss requests and releases resources form
  oss.  

*/


#include "user_process.h"

int main(int argc, char const *argv[])
{

  // set up interrupt signals
  if (-1 == setup_interrupt())
  {
    perror("Failed to setup handler for SIGPROF");
    return EXIT_FAILURE;
  }

  if (EXIT_FAILURE == get_command_args(argc, argv, &runTime))
  {
    return EXIT_FAILURE;
  }

  // connect to shm
  int shmid = attach_shm(SHMKEY, sizeof(SysClock));
  if (EXIT_FAILURE == shmid)
  {
    return EXIT_FAILURE;
  }

  // attach shm
  SysClock *sysClock = (SysClock *)(shmat(shmid, 0, 0));

  // set up message queue
  char *fp = "msq_queue.txt";
  key_t key = get_message_queue_key(fp);
  if (EXIT_FAILURE == key)
  {
    return EXIT_FAILURE;
  }
  int msqid = attach_message_queue(key);
  if (EXIT_FAILURE == msqid)
  {
    return EXIT_FAILURE;
  }

while(1){






} // end while 


  // detached shared memory
  if (-1 == shmdt(sysClock))
  {
    perror("shmdt failed to detach shared memory");
  }

  // detached from message queue

  return 0;
}
