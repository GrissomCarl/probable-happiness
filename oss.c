/*
  Author: Carl Grissom
  Date: 02/29/2024
  Filename: oss.c

  Description: CMP SCI 4760 project 2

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

enum status
{
  ending = 1
};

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
  SysClock nextLaunch = {0};
  int currentSimul = 0;
  // exec arg array and parameter buffers
  char *user_args[3];
  user_args[0] = "./user";
  char seconds[50] = "0";
  char nano[50] = "0";

  // create 
  char * fp = "msg_queue.txt";
  system("touch msg_queue.txt");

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
    printf("failed to get options\n");
    print_usage(argv[0]);
    return EXIT_FAILURE;
  }

  // create shared memory
  if (EXIT_FAILURE == (shmid = create_shm(SHMKEY, sizeof(SysClock))))
  {
    printf("Failed to create shared memory\n");
    return EXIT_FAILURE;
  }

  // get message queue key
  if (EXIT_FAILURE == (msqkey = get_message_queue_key(fp)))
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
  fd = fopen(parameters.logfile, "w+");
  // print initial status and proccess table
  print_status(mainClock, argv[0]);
  print_pcb(processTable, p_table_size);

  // main loop
  while (RUN)
  {

    increment_clock(mainClock, INC_CLOCK, currentSimul);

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
        processTable[running_index].occupied = 0;
        currentSimul -= 1;
      }
    }  

    // fork new process if possible
    if ((currentSimul < parameters.simul) && childrenToLaunch)
    {
      if ((nextLaunch.sec < mainClock->sec) || 
          (nextLaunch.sec == mainClock->sec && 
           nextLaunch.nano <= mainClock->nano))
      {
        sprintf(seconds, "%u", (int)get_random(1, parameters.limit));
        sprintf(nano, "%lu", get_random(0, BILLION));
        user_args[1] = seconds;
        user_args[2] = nano;
        pid_t pid = fork();
        if (0 == pid)
        {
          execlp(user_args[0], user_args[0], user_args[1], user_args[2], NULL);
        }
        else
        {
          childrenToLaunch -= 1;
          currentSimul += 1;
          nextLaunch.sec = mainClock->sec + ((mainClock->nano + (parameters.launchInt * MILLION)) / BILLION);
          nextLaunch.nano = (mainClock->nano + (parameters.launchInt * MILLION)) % BILLION;
          processTable[processIndex].occupied = 1;
          processTable[processIndex].pid = pid;
          processTable[processIndex].startSeconds = mainClock->sec;
          processTable[processIndex].startNano = mainClock->nano;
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
  
    // print status every half second
    if (0 == (mainClock->nano % HALF_SEC_AP))
    {
      print_status(mainClock, argv[0]);
      print_pcb(processTable, p_table_size);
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
        processTable[i].occupied = 0;
      }
    }
  }

  // print final status
  print_status(mainClock, argv[0]);
  print_pcb(processTable, p_table_size);

  if (-1 == shmdt(mainClock)) {
    perror("shmdt failed to detach shared memory");
  }
  
  if (-1 == shmctl(shmid, IPC_RMID, NULL)) {
    perror("shmctl failed to remove id.");
  }

  if (-1 == msgctl(msqid, IPC_RMID, NULL)) {
    perror("msgctl failed to remove message queue.");
  }

  return 0;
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
  fprintf(stderr, "%s %s ", "usage:",name);
  fprintf(stderr, "%s\n",  "[-h] [-n proc] [-s simul] [-t timeLimitForChildren] [-i intervalInMsToLaunchChildren] [-f logfile]");
  fprintf(stderr, "\t%s\n", "h -- help: prints help and usage information");
  fprintf(stderr, "\t%s\n", "n -- proc: the total number of processes to spawn valid values are 1 - 40.");
  fprintf(stderr, "\t%s\n", "s -- simul: the number of processes to run simultaneously valid values 1 - 10.");
  fprintf(stderr, "\t%s\n", "t -- timeLimitForChildren: t + random nanoseconds is the maximum time a child process will run. Valid values are 1 - 59.");
  fprintf(stderr, "\t%s\n", "i -- intervalInMsToLaunchChildren: the minimum amount of time in milliseconds between child processes being launched. Valid values are 0 - 1000");
  fprintf(stderr, "\t%s %s %s\n\n", "f -- logfile: the path to log file where", name, "output is written in addition to stdout");
  
  fprintf(stderr, "%s %s ", "has a runtime limit of 60 real world seconds. Clock time reported by", name);
  fprintf(stderr,"%s %s\n\n", "is an estimated as the clock is estimated and not accurate with a real world clock.\n", name);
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
  while (-1 != (opt = getopt(argc, argv, cmd_options)))
  {
    switch (opt)
    {
    case 'h':
      // print usage
      print_usage(argv[0]);
      return EXIT_FAILURE;
      break;
    case 'n':
      // create and check for limit of number of processes
      // assign value to proc
      proc_set = assign_parameter(optarg, &params->proc);
      // error check
      if ((0 == proc_set) || (0 > params->proc) || (40 < params->proc))
      {
        fprintf(stderr, "-n proc - invalid parameter: %s\n", optarg);
        print_usage(argv[0]);
        return EXIT_FAILURE;
      }
      break;

    case 's':
      // assign value to simul
      simul_set = assign_parameter(optarg, &params->simul);
      // error check
      if ((0 == simul_set) || (0 > params->simul) || (10 < params->simul))
      {
        fprintf(stderr, "-s simul - invalid parameter: %s\n", optarg);
        print_usage(argv[0]);
        return EXIT_FAILURE;
      }
      break;

    case 't':
      // assign value to iter
      limit_set = assign_parameter(optarg, &params->limit);
      // error check
      if ((0 == limit_set) || (0 > params->limit) || (59 < params->limit))
      {
        fprintf(stderr, "-t timeLimitForChildren - invalid parameter: %s\n", optarg);
        print_usage(argv[0]);
        return EXIT_FAILURE;
      }
      break;

    case 'i':
      // assign value to limit
      iterval_set = assign_parameter(optarg, &params->launchInt);
      // error check
      if ((0 == iterval_set) ||
          (0 > params->launchInt) ||
          (100000 < params->simul))
      {
        fprintf(stderr, "-i intervalInMsToLaunchChildren - \
                        invalid parameter: %s\n",
                optarg);
        print_usage(argv[0]);
        return EXIT_FAILURE;
      }
      break;
    case 'f':
      params->logfile = optarg;
      // TODO: error checking

      break;

    case '?':
      // invalid option entered
      printf("Invalid option supplied: %c\n", optopt);
    default:
      print_usage(argv[0]);
      return EXIT_FAILURE;
    }
  }
  if (iterval_set && simul_set && limit_set && proc_set)
  {
    return EXIT_SUCCESS;
  }
  return EXIT_FAILURE;
}

void print_pcb(PCB table[], int tableSize)
{
  printf("Process Table:\n");
  printf("Entry Occupied PID  StartS  StartN\n");
  for (int i = 0; i < tableSize; i++)
  {
    printf("%d \t", i);
    printf("%d \t", table[i].occupied);
    printf("%d \t", table[i].pid);
    printf("%u \t", table[i].startSeconds);
    printf("%d \n", table[i].startNano);
  }
}

void print_status(SysClock *clock, char *name)
{
  printf("%s PID: %d SysClockS: %u SysClockNano: %llu\n", name, getpid(), clock->sec, clock->nano);
}

long unsigned get_random(int min, long unsigned max)
{
  // returns a random number between min and max
  long unsigned randValue = rand();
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
  int char_written = fprintf(fd, "%s: Sending message to worker %d PID %d at time %u:%llu\n", name, id, pid, p_time.sec, p_time.nano);
  return char_written;
}

int log_receive_message(FILE *fd, int id, int pid, SysClock p_time, char *name)
{
  int char_written = fprintf(fd, "%s: Receiving message from worker %d PID %d at time %u:%llu\n", name, id, pid, p_time.sec, p_time.nano);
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

