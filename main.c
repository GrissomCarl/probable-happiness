/*
  Author:	Carl Grissom

  Date:	03/16/2024

  Filename:	main.c



  Description: main driver for project 4 "oss".
  oss.* has been separated into multiple files as it seemed, as some
  functions groups belonged in their own files, and the size of the
  file was becoming difficult to work with.

*/

#include "main.h"

int main(int argc, char *const argv[])
{
  int msqid;
  int shmid;
  Run_Options parameters;
  key_t msqkey;
  Msg_Buffer snd_buffer;
  Msg_Buffer rcv_buffer;
  FILE *fd;
  unsigned childrenToLaunch;
  SysClock launchClock = {0};
  int currentSimul = 0;
  int totalLinesPrinted = 0;
  int processesCompleted = 0;
  // exec arg array and parameter buffers
  char *user_args[3];
  user_args[0] = "./user";
  char seconds[50] = "0";
  char nano[50] = "0";

  SysClock spinTime = {0};
  SysClock waitTime = {0};
  SysClock dispatchTime = {0};
  SysClock processRunTime = {0};

  int p_table_size = 20;
  int blockedTableSize = 20;
  int mlfqSize = 20;

  PCB *blockedQueue[blockedTableSize];
  int blockedQueueHead = 0;
  int blockedQueueTail = 0;

  // create
  char *msq_file = "msq_queue.txt";
  system("touch msq_queue.txt");

  // set random seed to clock time
  srand((unsigned)time(NULL));

  int spinTimeNano = MILLION;
  int newProcessTimeNano = MILLION;
  int dispatchTimeNano = CLOCK_INC;

  // set up interrupt signals
  if (EXIT_FAILURE == setupinterrupt())
  {
    perror("Failed to setup handler for SIGPROF");
    return EXIT_FAILURE;
  }

  // setup interval timer
  if (EXIT_FAILURE == setupitimer())
  {
    perror("Failed to setup the ITIMER_PROF interval timer.");
    return EXIT_FAILURE;
  }

  // get command options
  if (EXIT_FAILURE == get_options(argc, argv, cmd_options, &parameters))
  {
    return EXIT_FAILURE;
  }

  // create shared memory
  if (-1 == (shmid = create_shm(SHMKEY, sizeof(SysClock))))
  {
    printf("Failed to create shared memory\n");
    return EXIT_FAILURE;
  }

  // get message queue key
  if (-1 == (msqkey = get_message_queue_key(msq_file)))
  {
    printf("Failed to get msq key\n");
    return EXIT_FAILURE;
  }

  // attach message queue
  if (-1 == (msqid = create_message_queue(msqkey)))
  {
    printf("failed to attach msq\n");
    return EXIT_FAILURE;
  }

  // attach shared memory
  SysClock *mainClock = (SysClock *)(shmat(shmid, 0, 0));

  // initialize clock
  set_clock(mainClock, 0, 0);
  // create process table
  int processIndex = 0;
  int running_index = 0;
  PCB processTable[p_table_size];
  initialize_process_table(processTable, p_table_size);
  childrenToLaunch = parameters.proc;
  unsigned launch_interval_nano = parameters.launchInt * MILLION;
  // create initial process
  sprintf(seconds, "%u", (int)get_random(1, parameters.limit));
  sprintf(nano, "%u", get_random(0, BILLION));
  user_args[1] = seconds;
  user_args[2] = nano;

  pid_t pid = fork();
  if (0 == pid)
  { // launch initial process
    execlp(user_args[0], user_args[0], user_args[1], user_args[2], NULL);
  }
  else
  {
    // update process table after launch
    add_process_to_table(processTable, processIndex, pid, *mainClock);

    // update control variables
    currentSimul += 1;     // now have running child
    childrenToLaunch -= 1; // launched a child
    processIndex = 1;      // next empty process

    // update next launch
    increment_time(&launchClock, launch_interval_nano, 0);
  }

  SysClock statusClock = {0};
  // print initial status and proccess table
  fd = fopen(parameters.logfile, "w+");
  totalLinesPrinted += update_status(fd, processTable, *mainClock, argv[0], p_table_size);
  update_status(stdout, processTable, *mainClock, argv[0], p_table_size);

  // main loop
  while (1)
  {

    running_index = get_next_running_process(processTable, running_index, p_table_size);
    increment_time(mainClock, dispatchTimeNano, 0);
    totalLinesPrinted = print_status_update_on_time(fd, processTable, *mainClock, argv[0], p_table_size);

    int processTimeNano;
    if (-1 < running_index)
    {
      // log sending message
      totalLinesPrinted = log_send_messages(fd, running_index, processTable[running_index].pid, *mainClock, argv[0]);

      // send message to child
      snd_buffer.mtype = processTable[running_index].pid;
      snd_buffer.message = 10 * MILLION;
      send_message(msqid, &snd_buffer);

      // receive message to child
      int rcv = msgrcv(msqid, &rcv_buffer, sizeof(Msg_Buffer), getpid(), 0);

      // log receiving message
      if (rcv_buffer.message == snd_buffer.message)
      { // increment timers and log message
        increment_time(mainClock, rcv_buffer.message, 0);
        increment_time(&processRunTime, rcv_buffer.message, 0);
        totalLinesPrinted = log_receive_messages(fd, running_index, processTable[running_index].pid, *mainClock, argv[0]);
        // used entire time slice will need to move to next level
        // not implemented
      }
      else if (rcv_buffer.message > 0)
      { // increment timers and log message
        increment_time(mainClock, rcv_buffer.message, 0);
        increment_time(&processRunTime, rcv_buffer.message, 0);
        totalLinesPrinted = log_receive_messages(fd, running_index, processTable[running_index].pid, *mainClock, argv[0]);

        // process was blocked move to blocked queue
        blockedQueue[blockedQueueHead] = &processTable[running_index];
        blockedQueueTail += 1;

        // update the process table
        processTable[running_index].blocked = 1;
        processTable[running_index].eventBlockedUntilNano = mainClock->nano;
        processTable[running_index].eventBlockedUntilSec = mainClock->sec + 1;

        // process is block reduce currently running processes
        currentSimul -= 1;
      }
      else
      { // process is terminating
        if (0 == rcv_buffer.message)
        { // process time is over called no longer running process
          increment_time(mainClock, spinTimeNano, 0);
          increment_time(&spinTime, spinTimeNano, 0);
          totalLinesPrinted = print_status_update_on_time(fd, processTable, *mainClock, argv[0], p_table_size);
        }
        else
        { // process is self terminating early
          increment_time(mainClock, -(rcv_buffer.message), 0);
          increment_time(&processRunTime, -(rcv_buffer.message), 0);
          totalLinesPrinted = print_status_update_on_time(fd, processTable, *mainClock, argv[0], p_table_size);
        }
        // finish termination of process
        totalLinesPrinted = log_receive_messages(fd, running_index, processTable[running_index].pid, *mainClock, argv[0]);
        totalLinesPrinted = log_termination_messages(fd, running_index, processTable[running_index].pid, argv[0]);
        
        // wait for termination
        wait(0);
        
        // update proccess table
        remove_process_from_table(processTable, running_index);
        
        processesCompleted += 1;
        currentSimul -= 1;

      }
    }
    else
    {
      // spin once
      increment_time(mainClock, spinTimeNano, 0);
      increment_time(&spinTime, spinTimeNano, 0);
      totalLinesPrinted = print_status_update_on_time(fd, processTable, *mainClock, argv[0], p_table_size);
    }

    // fork new process if possible
    if ((currentSimul < parameters.simul) && childrenToLaunch)
    {
      if (a_greaterThanEqual_b(*mainClock, launchClock))
      {
        sprintf(seconds, "%u", (int)get_random(0, parameters.limit));
        sprintf(nano, "%u", get_random(0, BILLION));
        user_args[1] = seconds;
        user_args[2] = nano;
        pid = fork();
        if (0 == pid)
        {
          execlp(user_args[0], user_args[0], user_args[1], user_args[2], NULL);
        }
        else
        {
          childrenToLaunch -= 1;
          currentSimul += 1;

          increment_time(&launchClock, launch_interval_nano, 0);
          add_process_to_table(processTable, processIndex, pid, *mainClock);

          // check process table for next unoccupied
          processIndex = get_empty_process(processTable, processIndex, p_table_size);
          if (-1 == processIndex)
          {
            fprintf(stderr, "%s\n", "process table is full exiting...");
            break;
          }
        }
        increment_time(mainClock, newProcessTimeNano, 0);
        totalLinesPrinted = print_status_update_on_time(fd, processTable, *mainClock, argv[0], p_table_size);
      }
    }

    // check if all processes have ended
    if (0 == currentSimul && 0 == childrenToLaunch)
    {
      // all processes completed exit loop
      break;
    }

  } // end while (RUN)

  // check if signal ended looped
  if (1 == interrupted)
  {
    // sighandler ended loop send SIGTERM to children
    for (int i = 0; i < p_table_size; i++)
    {
      if (1 == processTable[i].occupied)
      {
        kill(processTable[i].pid, SIGTERM);
        waitpid(processTable[i].pid, NULL, 0);
        remove_process_from_table(processTable, i);
        // processTable[i].occupied = 0;
      }
    }
  }

  if (-1 == shmdt(mainClock))
  {
    perror("shmdt failed to detach shared memory");
  }

  if (-1 == shmctl(shmid, IPC_RMID, NULL))
  {
    perror("shmctl failed to remove id.");
  }

  if (-1 == msgctl(msqid, IPC_RMID, NULL))
  {
    perror("msgctl failed to remove message queue.");
  }

  return EXIT_SUCCESS;
}

// signal handler handler
static void myhandler(int s)
{
  // handler will end loop
  int errsave;
  errsave = errno;
  interrupted = 1;
  errno = errsave;
}

// catch interrupts
static int setupinterrupt(void)
{ /* set up myhandler for SIGPROF */
  struct sigaction act;
  act.sa_handler = myhandler;
  act.sa_flags = 0;
  return (sigemptyset(&act.sa_mask) || sigaction(SIGINT, &act, NULL) || sigaction(SIGPROF, &act, NULL));
}

// set up time for program run time
static int setupitimer(void)
{ /* set ITIMER_PROF for 2-second intervals */
  struct itimerval value;
  value.it_interval.tv_sec = RunT;
  value.it_interval.tv_usec = 0;
  value.it_value = value.it_interval;
  return (setitimer(ITIMER_PROF, &value, NULL));
}
