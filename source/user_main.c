/*
  Author:	Carl Grissom
  Date:	04/22/2024
  Filename:	user_main.c

  Description:

*/
#include <errno.h>
#include <limits.h>
#include <signal.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <sys/shm.h>

#include "my_timer.h"
#include "shared.h"
#include "user_process.h"

// declare sigterm handler
static void my_handler(int s);
static int set_up_interrupt(void);

static key_t get_message_queue_key(char *file_path);
static int attach_message_queue(key_t key);
static int send_message(Msg_Buffer *buffer);
static int attach_shm();

static int msqid;
static int clockShmID;
My_Timer *systemClock;

int main(int argc, char const *argv[])
{
  /* set up signal handler */
  if (-1 == set_up_interrupt())
  {
    perror("Failed to set up handler for SIGTERM");
    return EXIT_FAILURE;
  }

  /* attach shared memory system clock */
  clockShmID = attach_shm();
  if (-1 == clockShmID)
  {
    printf("failed to attach sysClock\n");
    return EXIT_FAILURE;
  }

  /* attach message queue */
  char *msqFile = "msq_queue.txt";
  key_t msqKey = get_message_queue_key(msqFile);
  if (-1 == msqKey)
  {
    printf("failed to get message queue key\n");
    return EXIT_FAILURE;
  }
  msqid = attach_message_queue(msqKey);
  if (-1 == msqid)
  {
    printf("failed to get message queue ID\n");
    return EXIT_FAILURE;
  }

  /* loop control  */
  enum status
  {
    terminated,
    running
  };
  enum status state = running;

  /* variable declarations */;
  systemClock = (My_Timer *)(shmat(clockShmID, 0, 0));
  Msg_Buffer *sndBuffer;
  Msg_Buffer *rcvBuffer;
  int requestCount = 0;
  int checkTermination = requests_before_term_check();
  sndBuffer->mtype = getppid();
  My_Timer currentTime;
  
  /* main loop */
  do
  {
    /* generate memory request */
    int request = getRequest();
    currentTime = copy_timer(*systemClock);
    if (0 < request) {
      printf("process %d: requesting read address %06d at time %u:%09u\n", getpid(), request, currentTime.sec, currentTime.nano);
    } else {
      printf("process %d: requesting write address %06d at time %u:%09u\n", getpid(), -(request), currentTime.sec, currentTime.nano);
    }

    /* send request to oss */
    sndBuffer->message = request;
    send_message(sndBuffer);

    /* wait for response */
    int rcvStatus = msgrcv(msqid, rcvBuffer, sizeof(Msg_Buffer), getpid(), 0);
    currentTime = copy_timer(*systemClock);
    printf("process %d: request granted at time %u:%09u\n", getpid(), currentTime.sec, currentTime.nano);
    requestCount += 1;
    
    /* check for termination */
    if (requestCount == checkTermination)
    {
      if (going_to_terminate)
      {
        state = terminated;
        sndBuffer->message = INT_MAX;
        send_message(sndBuffer);
      } else {
        checkTermination = requests_before_term_check();
      }
    }

  } while (state == running);
  /* end main loop */

shutdown:
  /* detach shared memory */
  if (-1 == shmdt(systemClock)) {
    perror("shmdt failed to detach system clock\n");
  }

  /* detach message queue */

  return 0;
}

// define sigterm handler

// declare sigterm handler
static void my_handler(int s)
{
  // handler will end loop
  int errsave;
  errsave = errno;
  Msg_Buffer terminationMessage;
  terminationMessage.mtype = getppid();
  terminationMessage.message = INT_MAX;
  send_message(&terminationMessage);
  if (-1 == shmdt(systemClock))
  {
    perror("shmdt failed to detach clock during SIGTERM\n");
  }
  errno = errsave;
}

static int set_up_interrupt(void)
{ /* set up my_handler for SIGTERM */
  struct sigaction act;
  act.sa_handler = my_handler;
  act.sa_flags = 0;
  return (sigemptyset(&act.sa_mask) || sigaction(SIGTERM, &act, NULL));
}

static int attach_message_queue(key_t key)
{
  int msqid = msgget(key, 0644);
  if (-1 == msqid)
  {
    perror("failed to attach message queue");
  }
  return msqid;
}

static int send_message(Msg_Buffer *buffer)
{
  size_t size = sizeof(Msg_Buffer) - sizeof(long);
  return msgsnd(msqid, buffer, size, 0);
}

static int attach_shm()
{

  int shmid = shmget(clockShmID, sizeof(My_Timer), 0644);
  if (-1 == shmid)
  {
    perror("shmget failed to attach clock shared memory");
  }
  return shmid;
}

static key_t get_message_queue_key(char *file_path)
{
  key_t key = ftok(file_path, 1);
  if (-1 == key)
  {
    perror("failed to get message queue key");
  }
  return key;
}