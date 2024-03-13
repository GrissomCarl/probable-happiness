/*
  Author: Carl Grissom
  Date: 03/06/2024
  Filename: oss.c

  Description: CMP SCI 4760 project 3

  Creates and manages -s simultaneous executions of the user process until all
  -n process have been completed. management process will start processes with
  time between 1 and -t, with no less than -i "nano seconds" between launching
  a child process.
  Every half "second" management process will output status including process
  table.

  Program should terminate after 60 seconds and catch cntrl-c freeing shared
  memory and terminating all children.

  Example Status:

  OSS PID: xx SysClocks: X SysClockNano: xx
  Process Table:
  Entry Occupied PID StartS StartN
    x      x       x     x     x
    x      x       x     x     x
    x      x       x     x     x
    ...
*/

#include "oss.h"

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
  // exec arg array and parameter buffers
  char *user_args[3];
  user_args[0] = "./user";
  char seconds[50] = "0";
  char nano[50] = "0";

  // create
  char *msq_file = "msq_queue.txt";
  system("touch msq_queue.txt");

  // set random seed to clock time
  srand((unsigned)time(NULL));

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
  if (EXIT_FAILURE == (shmid = create_shm(SHMKEY, sizeof(SysClock))))
  {
    printf("Failed to create shared memory\n");
    return EXIT_FAILURE;
  }

  // get message queue key
  if (EXIT_FAILURE == (msqkey = get_message_queue_key(msq_file)))
  {
    printf("Failed to get msq key\n");
    return EXIT_FAILURE;
  }

  // attach message queue
  if (EXIT_FAILURE == (msqid = create_message_queue(msqkey)))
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
  unsigned launch_interval_nano = parameters.launchInt*MILLION;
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
    /* processTable[processIndex].occupied = 1;
    processTable[processIndex].pid = pid;
    processTable[processIndex].startSeconds = mainClock->sec;
    processTable[processIndex].startNano = mainClock->nano; */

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
  update_status(fd, processTable, statusClock, argv[0], p_table_size);
  update_status(stdout, processTable, statusClock, argv[0], p_table_size);
  increment_time(&statusClock, HALF_BILL, 0);
  long unsigned prev_nano;
  // main loop
  while (RUN)
  {
    prev_nano = mainClock->nano;

    increment_time(mainClock, CLOCK_INC, 0);

    // print status every half second
    if (prev_nano > mainClock->nano)
    { // time to status print X:0
      update_status(fd, processTable, statusClock, argv[0], p_table_size);
      update_status(stdout, processTable, statusClock, argv[0], p_table_size);
      increment_time(&statusClock, HALF_BILL, 0);
    }
    else if ((HALF_BILL > prev_nano) && (mainClock->nano >= HALF_BILL))
    { // time to status print X:500000000
      update_status(fd, processTable, statusClock, argv[0], p_table_size);
      update_status(stdout, processTable, statusClock, argv[0], p_table_size);
      increment_time(&statusClock, HALF_BILL, 0);
    }
    else
    { // do nothing
      ;
    }


    // calculate next child
    running_index = get_next_running_process(running_index, processTable, p_table_size);
    if (-1 < running_index)
    {
      // log sending message
      log_send_messages(fd, running_index, processTable[running_index].pid, *mainClock, argv[0]);

      // send message to child
      snd_buffer.mtype = processTable[running_index].pid;
      snd_buffer.message = 0;
      send_message(msqid, &snd_buffer);

      // receive message to child
      int rcv = msgrcv(msqid, &rcv_buffer, sizeof(Msg_Buffer), getpid(), 0);

      // log receiving message
      log_receive_messages(fd, running_index, processTable[running_index].pid, *mainClock, argv[0]);

      // if terminating
      if (1 == rcv_buffer.message)
      {
        log_termination_messages(fd, running_index, processTable[running_index].pid, argv[0]);
        // wait for termination
        wait(0);
        // update proccess table
        remove_process_from_table(processTable, running_index);
        //processTable[running_index].occupied = 0;
        currentSimul -= 1;
      }
    }

    // fork new process if possible
    if ((currentSimul < parameters.simul) && childrenToLaunch)
    {
      if ((launchClock.sec < mainClock->sec) ||
          (launchClock.sec == mainClock->sec &&
           launchClock.nano <= mainClock->nano))
      {
        sprintf(seconds, "%u", (int)get_random(1, parameters.limit));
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
          add_process_to_table(processTable,processIndex,pid, *mainClock);
          /* processTable[processIndex].occupied = 1;
          processTable[processIndex].pid = pid;
          processTable[processIndex].startSeconds = mainClock->sec;
          processTable[processIndex].startNano = mainClock->nano; */

          // check process table for next unoccupied
          processIndex = get_empty_process(processIndex, processTable, p_table_size);
          if (-1 == processIndex)
          {
            fprintf(stderr, "%s\n", "process table is full exiting...");
            break;
          }
        }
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
  if (0 == RUN)
  {
    // sighandler ended loop send SIGTERM to children
    for (int i = 0; i < p_table_size; i++)
    {
      if (1 == processTable[i].occupied)
      {
        kill(processTable[i].pid, SIGTERM);
        waitpid(processTable[i].pid, NULL, 0);
        remove_process_from_table(processTable, i);
        //processTable[i].occupied = 0;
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
  RUN = 0;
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

void print_usage(const char *name)
{
  fprintf(stderr, "%s %s ", "usage:", name);
  fprintf(stderr, "%s\n", "[-h] [-n proc] [-s simul] [-t timeLimitForChildren] [-i intervalInMsToLaunchChildren] [-f logfile]");
  fprintf(stderr, "\t%s\n", "h -- help: prints help and usage information");
  fprintf(stderr, "\t%s\n", "n -- proc: the total number of processes to spawn valid values are 1 - 40.");
  fprintf(stderr, "\t%s\n", "s -- simul: the number of processes to run simultaneously valid values 1 - 10.");
  fprintf(stderr, "\t%s\n", "t -- timeLimitForChildren: t + random nanoseconds is the maximum time a child process will run. Valid values are 1 - 59.");
  fprintf(stderr, "\t%s\n", "i -- intervalInMsToLaunchChildren: the minimum amount of time in milliseconds between child processes being launched. Valid values are 0 - 1000");
  fprintf(stderr, "\t%s %s %s\n", "f -- logfile: the path to log file where", name, "output is written in addition to stdout");
  fprintf(stderr, "\t\t%s\n\n", "log file has a path limit of 100 chars.");
  fprintf(stderr, "%s %s ", name, "has a runtime limit of 60 real world seconds. Clock time reported by");
  fprintf(stderr, "%s %s\n\n", name, "is an estimated and not accurate with a real world clock.\n");
}

int assign_parameter(char *s, int *set)
{
  return sscanf(s, "%d", set);
}

int get_options(int argc, char *const argv[], char *cmd_options, Run_Options *params)
{
  if (2 > argc)
  {
    print_usage(argv[0]);
    return EXIT_FAILURE;
  }
  char opt;
  int proc_set = 0;
  int simul_set = 0;
  int limit_set = 0;
  int iterval_set = 0;
  int lfp_length = 0;

  while (-1 != (opt = getopt(argc, argv, cmd_options)))
  {
    switch (opt)
    {
    case 'h':
      break;
    case 'n':
      // create and check for limit of number of processes
      // assign value to proc
      proc_set = assign_parameter(optarg, &params->proc);
      // error check
      if ((0 >= proc_set) || (0 > params->proc) || (40 < params->proc))
      {
        // fprintf(stderr, "-n proc - invalid parameter: %s\n", optarg);
        proc_set = 0;
      }
      break;

    case 's':
      // assign value to simul
      simul_set = assign_parameter(optarg, &params->simul);
      // error check
      if ((0 >= simul_set) || (0 > params->simul) || (10 < params->simul))
      {
        // fprintf(stderr, "-s simul - invalid parameter: %s\n", optarg);
        simul_set = 0;
      }
      break;

    case 't':
      // assign value to iter
      limit_set = assign_parameter(optarg, &params->limit);
      // error check
      if ((0 >= limit_set) || (0 > params->limit) || (59 < params->limit))
      {
        // fprintf(stderr, "-t timeLimitForChildren - invalid parameter: %s\n", optarg);
        limit_set = 0;
      }
      break;

    case 'i':
      // assign value to limit
      iterval_set = assign_parameter(optarg, &params->launchInt);
      // error check
      if ((0 >= iterval_set) ||
          (0 > params->launchInt) ||
          (100000 < params->simul))
      {
        //fprintf(stderr, "-i intervalInMsToLaunchChildren - \
                        invalid parameter: %s\n",optarg);
        iterval_set = 0;
      }
      break;
    case 'f':
      lfp_length = sscanf(optarg, "%s", params->logfile);
      if (0 >= lfp_length)
      {
        // printf("failed to set log file path: %s\n", optarg);
        lfp_length = 0;
      }
      break;

    case '?':
      // invalid option entered
      printf("Invalid option supplied: %c\n", optopt);
      break;
    default:
      break;
    }
  }
  if (iterval_set && simul_set && limit_set && proc_set && lfp_length)
  {
    return EXIT_SUCCESS;
  }
  else
  {
    print_usage(argv[0]);
  }
  return EXIT_FAILURE;
}

unsigned get_random(int min, unsigned max)
{
  // returns a random number between min and max
  unsigned randValue = rand();
  return ((randValue % max) + min);
}

int get_empty_process(int currentIndex, PCB *processTable, int tableSize)
{
  int open = -1;
  for (int x = 0; x <= tableSize; x++)
  {
    int i = (x + currentIndex) % tableSize;
    if (processTable[i].occupied == 0)
    {
      open = i;
      break;
    }
  }
  return open;
}

int get_next_running_process(int currentIndex, PCB processTable[], int tableSize)
{
  int open = -1;
  for (int x = 1; x <= tableSize + 1; x++)
  {
    int i = (x + currentIndex) % tableSize;
    if (processTable[i].occupied == 1)
    {
      open = i;
      break;
    }
  }
  return open;
}

int find_process_index(int pid, PCB *processTable, int tableSize)
{
  int found = -1;
  for (int i = 0; i < tableSize; i++)
  {
    if (pid == processTable[i].pid)
    {
      found = i;
      break;
    }
  }
  return found;
}

int log_send_message(FILE *fd, int id, int pid, SysClock p_time, char *name)
{
  int char_written = fprintf(fd, "%s: Sending message to worker %d PID %d at time %u:%09llu\n", name, id, pid, p_time.sec, p_time.nano);
  return char_written;
}

int log_receive_message(FILE *fd, int id, int pid, SysClock p_time, char *name)
{
  int char_written = fprintf(fd, "%s: Receiving message from worker %d PID %d at time %u:%09llu\n", name, id, pid, p_time.sec, p_time.nano);
  return char_written;
}

int log_termination(FILE *fd, int id, int pid, char *name)
{
  int char_written = fprintf(fd, "%s: Worker %d PID %d planning to terminate.\n", name, id, pid);
  return char_written;
}

void initialize_process_table(PCB *processTable, int p_table_size)
{
  for (int i = 0; i < p_table_size; i++)
  {
    processTable[i].occupied = 0;
    processTable[i].pid = 0;
    processTable[i].startSeconds = 0;
    processTable[i].startNano = 0;
  }
}

void log_send_messages(FILE *fd, int id, int pid, SysClock clock, char *name)
{
  log_send_message(fd, id, pid, clock, name);
  log_send_message(stdout, id, pid, clock, name);
}

void log_receive_messages(FILE *fd, int id, int pid, SysClock clock, char *name)
{
  log_receive_message(fd, id, pid, clock, name);
  log_receive_message(stdout, id, pid, clock, name);
}

void log_termination_messages(FILE *fd, int id, int pid, char *name)
{
  log_termination(fd, id, pid, name);
  log_termination(stdout, id, pid, name);
}

void print_pcb(FILE *fd, PCB table[], int tableSize)
{
  fprintf(fd, "Process Table:\n");
  fprintf(fd, "| Entry | Occupied |    PID   |  StartS |    StartN    |\n");
  for (int i = 0; i < tableSize; i++)
  {
    fprintf(fd, "|%4d%3s|", i, " ");
    fprintf(fd, "%5d%5s|", table[i].occupied, " ");
    fprintf(fd, "%8d%2s|", table[i].pid, " ");
    fprintf(fd, "%5u%4s|", table[i].startSeconds, " ");
    fprintf(fd, "   %09d%2s|\n", table[i].startNano, " ");
  }
}

void print_status(FILE *fd, SysClock clock, char *name)
{
  fprintf(fd, "%s PID: %d SysClockS: %u SysClockNano: %09llu\n", name, getpid(), clock.sec, clock.nano);
}

void update_status(FILE *fd, PCB table[], SysClock clock, char *name, int tableSize)
{
  print_status(fd, clock, name);
  print_pcb(fd, table, tableSize);
}

void add_process_to_table(PCB *processTable, int index, pid_t pid, SysClock time) {
  processTable[index].occupied = 1;
  processTable[index].pid = pid;
  processTable[index].startSeconds = time.sec;
  processTable[index].startNano = time.nano;
}

void remove_process_from_table(PCB *processTable, int index) {
  processTable[index].occupied = 0;
}

void block_process_in_table(PCB *processTable, int index, pid_t pid, SysClock time) {
  processTable[index].blocked = 1;
  processTable[index].eventBlockedUntilSec = time.sec += 1;
  processTable[index].eventBlockedUntilNano = time.nano;
}