/*
  Author: Carl Grissom
  Date: 02/29/2024
  Filename: user.c

  Description: CMP SCI 4760 project 2

  This program takes "seconds" ("s") and nano "seconds" ("ns") as input
  then checks shared memory for current or start "s" and "ns", then loops until
  current = start + input outputting status every "second".

  Example call:
  ./worker 5 500000

*/

#include "user.h"

volatile int RUN = 1;

int main(int argc, char const *argv[])
{

  SysClock runTime;
  SysClock startTime;
  SysClock stopTime;
  char * fp = "msq_queue.txt";
  // set up interrupt signals
  if (-1 == setupinterrupt())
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

  SysClock currentTime;
  int iteration = 0;
  Msg_Buffer snd_buffer;
  Msg_Buffer rcv_buffer;
  
  // get first message from parent
  int rcv = msgrcv(msqid, &rcv_buffer, sizeof(Msg_Buffer), getpid(), 0);
  currentTime = copy_clock(sysClock);
  stopTime = set_stop_time(runTime, currentTime);
  print_status(currentTime, stopTime);
  printf("--just starting\n");

  // send parent reply
  snd_buffer.mtype = getppid();
  snd_buffer.message = 5;
  send_message(msqid, &snd_buffer);

  // loop checking clock in shm
  while (RUN)
  {
    int rcv = msgrcv(msqid, &rcv_buffer, sizeof(Msg_Buffer), getpid(), 0);
    
    currentTime = copy_clock(sysClock);
    print_status(currentTime, stopTime);
    
    if (((currentTime.sec == stopTime.sec) &&
              (currentTime.nano >= stopTime.nano)) ||
             (currentTime.sec > stopTime.sec))
    {
      printf("--terminating after sending message back to oss after %d\n", iteration);
      // send message
      snd_buffer.message = 1;
      RUN = 0;
    }
    else
    {
      printf("--%d iterations have passed since starting\n", iteration);
      snd_buffer.message = 2;
    }

    send_message(msqid, &snd_buffer);
    iteration += 1;
  }

  if (-1 == shmdt(sysClock))
  {
    perror("shmdt failed to detach shared memory");
  }

  return 0;
}

void print_status(SysClock time, SysClock term)
{

  printf("WORKER PID: %d PPID: %d ", getpid(), getppid());
  printf("SysClockS: %u SysClockNano: %llu ", time.sec, time.nano);
  printf("TermTimeS: %u TermTimeNano: %llu\n", term.sec, term.nano);
}

int get_command_args(int argc, char const *argv[], SysClock *clock)
{

  if (3 != argc)
  {
    // error invalid number of arguments
    fprintf(stderr, "%s %s ", "invalid number of args:", argv[0]);
    fprintf(stderr, "%s", "... exiting\n");
    return EXIT_FAILURE;
  }

  if (!(sscanf(argv[1], "%u", &clock->sec)))
  {
    fprintf(stderr, "%s", "failed to stop seconds\n");
    return EXIT_FAILURE;
  }

  if (!(sscanf(argv[2], "%lld", &clock->nano)))
  {
    fprintf(stderr, "%s", "failed to stop nanoseconds\n");
    return EXIT_FAILURE;
  }

  return EXIT_SUCCESS;
}

// SIG handler
static void myhandler(int s)
{
  // handler will end loop
  int errsave;
  errsave = errno;
  RUN = 0;
  errno = errsave;
}

static int setupinterrupt(void)
{ /* set up myhandler for SIGPROF */
  struct sigaction act;
  act.sa_handler = myhandler;
  act.sa_flags = 0;
  return (sigemptyset(&act.sa_mask) || sigaction(SIGTERM, &act, NULL));
}