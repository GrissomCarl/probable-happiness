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

  SysClock runTime = {0};
  SysClock startTime = {0};
  SysClock stopTime = {0};
  SysClock currentTime = {0};
  SysClock endOfTimeSlice = {0};

  srand(getpid());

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
  int shmid = attach_shm(CLKSHMKEY, sizeof(SysClock));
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

  int iteration = 0;
  Msg_Buffer snd_buffer;
  Msg_Buffer rcv_buffer;
  snd_buffer.mtype = getppid();
  int iNeedToGoToBed = 0;

  // loop checking clock in shm
  while (RUN)
  {

    // get message from parent
    int rcv = msgrcv(msqid, &rcv_buffer, sizeof(Msg_Buffer), getpid(), 0);
    // get current time and set stop time
    currentTime = copy_clock(sysClock);

    if (0 == iteration)
    { // initial iteration set stop time
      stopTime = add_time(runTime, currentTime);

      print_child_status(currentTime, stopTime);
      printf("--just starting\n");
    }
    else
    {
      print_child_status(currentTime, stopTime);
    }

    // What should we do
    // Check if it is past bed time
    if (a_greaterThanEqual_b(currentTime, stopTime))
    {
      // it is past bed time send back 0
      RUN = 0;
      snd_buffer.message = 0;
      printf("--terminating after sending message back to oss after %d iterations\n", iteration);
      send_message(msqid, &snd_buffer);
      break;
    }
    // not bedtime yet
    // set time time slice ends and length of time slice
    int maxTimeSlice = rcv_buffer.message;
    endOfTimeSlice = add_nano_seconds(currentTime, maxTimeSlice);
    // do we need to go to bed before the time slice ends
    if (a_greaterThanEqual_b(endOfTimeSlice, stopTime))
    {
      // it be past our bed time before a full time slice
      iNeedToGoToBed = 1;
      int timeUsedNano = time_diff_nano(stopTime, currentTime );
      printf("--terminating after sending message back to oss after %d iterations\n", iteration);
      RUN = 0;
      snd_buffer.message = -(timeUsedNano);
      send_message(msqid, &snd_buffer);
      break;
    } else if (i_am_terminating())
    {
      // not bed time yet; what will we do with our time slice
      // are we self terminating
      // return random -(1 - max runtime)
      snd_buffer.message = -(get_random(1, maxTimeSlice));
      RUN = 0;
      printf("--terminating after sending message back to oss after %d iterations\n", iteration);
      send_message(msqid, &snd_buffer);
      break;
    } // not self terminating
    else if (i_am_blocked())
    { // are we being interrupted
      // return random 1 - max runtime
      printf("--blocked process is waiting for IO\n");
      snd_buffer.message = (get_random(1, maxTimeSlice));
      send_message(msqid, &snd_buffer);
    }
    else
    {
      // we ran for max time slice
      snd_buffer.message = rcv_buffer.message;
      send_message(msqid, &snd_buffer);
      if (iteration)
      {
        printf("--%d iterations have passed since starting\n", iteration);
      }
    }
    // iteration complete increment iteration
    iteration += 1;
  }

  if (-1 == shmdt(sysClock))
  {
    perror("shmdt failed to detach shared memory");
  }

  return 0;
}

void print_child_status(SysClock time, SysClock term)
{
  printf("WORKER PID: %d PPID: %d ", getpid(), getppid());
  printf("SysClockS: %u SysClockNano: %09u ", time.sec, time.nano);
  printf("TermTimeS: %u TermTimeNano: %09u\n", term.sec, term.nano);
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
    fprintf(stderr, "%s", "failed to read stop seconds\n");
    return EXIT_FAILURE;
  }

  if (!(sscanf(argv[2], "%u", &clock->nano)))
  {
    fprintf(stderr, "%s", "failed to read stop nanoseconds\n");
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

int i_am_terminating()
{
  int terminating = 0;
  int chance_to_term = 1;
  int probability = get_random(0, 1000);
  if (probability < chance_to_term)
  {
    terminating = 1;
  }
  return terminating;
}

int i_am_blocked()
{
  int blocking = 0;
  int chance_to_term = 4;
  int probability = get_random(0, 100);
  if (probability < chance_to_term)
  {
    blocking = 1;
  }
  return blocking;
}

int time_used(int timeSlice)
{
  return get_random(100, timeSlice - 1);
}