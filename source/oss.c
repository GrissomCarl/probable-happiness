/*
  Author:	Carl Grissom
  Date:	04/03/2024
  Filename:	oss.c

  Description: simple operating system launches processes, communicates with
  running child processes, distributing or releasing requested resources, and
  checking for and eliminating deadlocks. See README for additional information.

*/

#include "oss.h"

int main(int argc, char *argv[])
{
  programName = argv[0];
  char *msq_file = "msq_queue.txt";
  system("touch msq_queue.txt");
  
    // set up interrupt signals
    if (-1 == oss_setup_interrupt())
    {
      perror("Failed to setup handler for SIGPROF");
      return EXIT_FAILURE;
    }

    // setup interval timer
    if (-1 == setup_itimer())
    {
      perror("Failed to setup the ITIMER_PROF interval timer.");
      return EXIT_FAILURE;
    }
  

  // get command options
  if (-1 == get_options(argc, argv))
  {
    return EXIT_FAILURE;
  }

  FILE *fd = fopen(logFile, "w+");
  fprintf(fd, "%s", "writing to test the file what what\n");
  // message queue variables
  int msqid;
  key_t msqkey;
  Msg_Buffer snd_buffer;
  Msg_Buffer rcv_buffer;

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

  // shared memory variables
  int clckShmId;
  int resShmId;

  // create simulated system clock shared memory
  if (-1 == (clckShmId = create_shm(CLKSHMKEY, sizeof(My_Timer))))
  {
    printf("Failed to create My Timer shared memory\n");
    return EXIT_FAILURE;
  }

  // attach shared memory
  My_Timer *sysClock = (My_Timer *)(shmat(clckShmId, 0, 0));

  // create max resource list shared memory
  if (-1 == (resShmId = create_shm(RESSHMKEY, sizeof(Allocation_Table))))
  {
    printf("Failed to create Max Allocation Table shared memory\n");
    return EXIT_FAILURE;
  }

  // attach max allocation table shared memory
  Allocation_Table *maxAllocation = (Allocation_Table *)shmat(resShmId, 0, 0);
  initialize_max_allocation_table(maxAllocation);

  Allocation_Table allocatedResources;
  initialize_empty_allocation_table(&allocatedResources);

  // create process table
  PCB processTable[PTSize];
  initialize_process_table(processTable, PTSize);

  char *childProcess = "./user_process";

  pid_t pid = fork();
  if (0 == pid)
  {
    execlp(childProcess, childProcess, NULL);
  }

  add_process_to_table(processTable, 0, pid, 0, 0);
  int processesToLaunch = numberOfProcesses - 1;
  int currentSimultaneous = 1;
  int nextProcessIndex = 1;
  // create clock for checking when new processes can be launched
  My_Timer nextProcessLaunchTime;
  set_timer(&nextProcessLaunchTime, 0, launchInterval);
  int blockedProcesses;
  int allProcessesCompleted = numberOfProcesses;
  // print status

  /*-----------------------main loop construction---------------------------------------------------------------------------*/
  printf("oss: starting main loop\n");
  // while still children to launch or in the system
  while (!interrupted && !allProcessesCompleted)
  {
    increment_timer(sysClock);

    // non blocking wait check to see if child termed
    int termedProcess = waitpid(-1, NULL, WNOHANG);
    if (0 < termedProcess)
    { // if child termed remove from process table and release resources
      printf("oss: child process termed release resources\n");
      int termedIndex = find_process_index(processTable, termedProcess, PTSize);
      deallocateProcessResources(&processTable[termedIndex].resources, &allocatedResources);
      remove_process_from_table(processTable, termedIndex);
      allProcessesCompleted -= 1;
    }

    // determine if child can be launched or unblocked
    if ((currentSimultaneous < numberOfSimultaneousProcesses) && processesToLaunch)
    { // can we unblock a blocked process waiting for resources
      if (blockedProcesses)
      {
      }
      else if (ta_greater_than_equal_tb(nextProcessLaunchTime, *sysClock))
      {
        pid_t pid = fork();
        if (0 == pid)
        {
          execlp(childProcess, childProcess, NULL);
        }
        add_process_to_table(processTable, nextProcessIndex, pid, sysClock->sec, sysClock->nano);
        processesToLaunch -= 1;
        currentSimultaneous += 1;
        nextProcessIndex = get_empty_process(processTable, nextProcessIndex, PTSize);
        add_nanoseconds(&nextProcessLaunchTime, launchInterval);
      }
    }

    // check for messages from children
    if (-1 == msgrcv(msqid, &rcv_buffer, sizeof(Msg_Buffer), 0, IPC_NOWAIT))
    {
      if (errno == ENOMSG)
      {
      }
      else
      {
        printf("oss: Got an error from msgrcv\n");
        perror("msgrcv");
        exit(1);
      }
    }
    else
    { // message from child
      if (0 < rcv_buffer.message)
      { //  resource request
        printf("oss: process: %ld requesting resource %d\n", rcv_buffer.mtype, rcv_buffer.message);
        snd_buffer.mtype = rcv_buffer.mtype;
        snd_buffer.message = 1;
        send_message(msqid, &snd_buffer);
      }
      else if (0 > rcv_buffer.message)
      { //  resource release
        printf("oss process: %ld releasing resource %d\n", rcv_buffer.mtype, -rcv_buffer.message);
      }
    }

    // check if it is time to print resource table

    { // is it time to run deadlock detection
    }

    { // is there a deadlock
      // term processes
    }

  } // end while (RUN)

  /*-------------------end main loop construction--------------------------------------------------------------------------*/

  /*----------------interrupt under construction---------------------------------------------------------------------------*/
  // check if signal ended looped
  if (1 == interrupted)
  {
    printf("signal interrupted operation shutting down.\n");
    printf("%u:%09u\n", sysClock->sec, sysClock->nano);
    // sighandler ended loop send SIGTERM to children
    for (int i = 0; i < PTSize; i++)
    {
      if (1 == processTable[i].occupied)
      {
        kill(processTable[i].pid, SIGTERM);
        waitpid(processTable[i].pid, NULL, 0);
        remove_process_from_table(processTable, i);
        processTable[i].occupied = 0;
      }
    }
  }

  /*---------------end interrupt construction------------------------------------------------------------------------------*/

  fclose(fd);

  // close sys clock shared memory
  if (-1 == shmdt(sysClock))
  {
    perror("shmdt failed to detach sys clock shared memory");
  }

  if (-1 == shmctl(clckShmId, IPC_RMID, NULL))
  {
    perror("shmctl failed to remove clckShmId.");
  }

  // close max resource allocation shared emmory
  if (-1 == shmdt(maxAllocation))
  {
    perror("shmdt failed to detach max allocation shared memory");
  }

  if (-1 == shmctl(resShmId, IPC_RMID, NULL))
  {
    perror("shmctl failed to remove resShmId.");
  }

  if (-1 == msgctl(msqid, IPC_RMID, NULL))
  {
    perror("msgctl failed to remove message queue.");
  }

  return EXIT_SUCCESS;

} /* end main */

void print_usage()
{
  fprintf(stderr, "%s %s ", "usage:", programName);
  fprintf(stderr, "%s\n", "[-h] [-n proc] [-s simul] [-i intervalInMsToLaunchChildren] [-f logfile]");
  fprintf(stderr, "\t%s\n", "h -- help: prints help and usage information");
  fprintf(stderr, "\t%s\n", "n -- proc: the total number of processes to spawn valid values are 1 - 100.");
  fprintf(stderr, "\t%s\n", "s -- simul: the number of processes to run simultaneously valid values 1 - 10.");
  fprintf(stderr, "\t%s\n", "i -- intervalInMsToLaunchChildren: the minimum amount of time in milliseconds between child processes being launched. Valid values are 0 - 1000");
  fprintf(stderr, "\t%s %s %s\n", "f -- logfile: the path to log file where", programName, "output is written in addition to stdout");
  fprintf(stderr, "\t\t%s\n\n", "log file has a path limit of 100 chars.");
  fprintf(stderr, "%s %s ", programName, "has a runtime limit of 5 real world seconds. Clock time reported by");
  fprintf(stderr, "%s %s\n\n", programName, "is an estimated and not accurate with a real world clock.\n");
}

int assign_parameter(char *s, int *set)
{
  return sscanf(s, "%u", set);
}

int get_options(int argc, char *argv[])
{
  if (2 > argc)
  {
    print_usage(programName);
    return -1;
  }

  int procSet = 1;
  int simulSet = 1;
  int intervalSet = 1;
  int logFileSet = 1;
  int logFPLength = 0;
  char opt;

  while (-1 != (opt = getopt(argc, argv, cmd_options)))
  {
    switch (opt)
    {
    case 'h':
      break;
    case 'n':
      // create and check for limit of number of processes
      // assign value to proc
      procSet = assign_parameter(optarg, &numberOfProcesses);
      // error check
      if ((0 >= procSet) || (0 > numberOfProcesses) || (100 < numberOfProcesses))
      {
        // fprintf(stderr, "-n proc - invalid parameter: %s\n", optarg);
        procSet = 0;
      }
      break;

    case 's':
      // assign value to simul
      simulSet = assign_parameter(optarg, &numberOfSimultaneousProcesses);
      // error check
      if ((0 >= simulSet) || (0 > numberOfSimultaneousProcesses) || (18 < numberOfSimultaneousProcesses))
      {
        // fprintf(stderr, "-s simul - invalid parameter: %s\n", optarg);
        simulSet = 0;
      }
      break;

    case 'i':
      // assign value to limit
      intervalSet = assign_parameter(optarg, &launchInterval);
      // error check
      if ((0 >= intervalSet) ||
          (0 > launchInterval) ||
          (100000 < launchInterval))
      {
        //fprintf(stderr, "-i intervalInMsToLaunchChildren - \
                        invalid parameter: %s\n",optarg);
        intervalSet = 0;
      }
      break;
    case 'f':
      logFPLength = sscanf(optarg, "%s", logFile);
      if (0 >= logFPLength)
      {
        // printf("failed to set log file path: %s\n", optarg);
        logFileSet = 0;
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

  int success;
  if (intervalSet && simulSet && procSet && logFPLength)
  {
    success = 0;
  }
  else
  {
    success = -1;
    print_usage(argv[0]);
  }
  return success;
}

// catch interrupts
static int oss_setup_interrupt(void)
{ /* set up myhandler for SIGPROF */
  struct sigaction act;
  act.sa_handler = my_handler;
  act.sa_flags = 0;
  return (sigemptyset(&act.sa_mask) || sigaction(SIGINT, &act, NULL) || sigaction(SIGPROF, &act, NULL));
}
// set up time for program run time
static int setup_itimer(void)
{ /* set ITIMER_PROF */
  struct itimerval value;
  value.it_interval.tv_sec = ossRunTime;
  value.it_interval.tv_usec = 0;
  value.it_value = value.it_interval;
  return (setitimer(ITIMER_PROF, &value, NULL));
}

// signal handler handler
static void my_handler(int s)
{
  // handler will end loop
  int errsave;
  errsave = errno;
  interrupted = 1;
  errno = errsave;
}

void deallocateProcessResources(Allocation_Table *released, Allocation_Table *available)
{
  for (int i = 0; i < released->size; i++)
  {
    available->max[i] += released->max[i];
    released->max[i] = 0;
  }
}

void main_loop()
{
  // while still children to launch or in the system
  while (1)
  {
    { // check to see if child termed
      // non blocking wait
      // if child termed
      // release resources
    }

    { // determine if child should be launched
    }
    { // can we unblock a blocked process waiting for resources
    }
    { // check for messages from children
    }
    { // if message from child
      // if resource request
      // if release
    }

    { // check if it is time to print resource table
    }

    { // is it time to run deadlock detection
    }

    { // is there a deadlock
      // term processes
    }

  } // end while (RUN)

  // check if signal ended looped
  if (1 == interrupted)
  {
    /*// sighandler ended loop send SIGTERM to children
    for (int i = 0; i < p_table_size; i++)
    {
      if (1 == processTable[i].occupied)
      {
        kill(processTable[i].pid, SIGTERM);
        waitpid(processTable[i].pid, NULL, 0);
        remove_process_from_table(processTable, i);
        // processTable[i].occupied = 0;
      }
    }*/
  }
}