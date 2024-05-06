/*
  Author:	Carl Grissom
  Date:	04/20/2024
  Filename:	oss.c

  Description:

*/

#include "oss.h"

enum terminated notTerminated = true;

int main(int argc, char *argv[])
{

  /* get run options */
  if (-1 == get_options(argc, argv, "hn:s:i:f:"))
  {
    return EXIT_FAILURE;
  }

  /* ------ setup signal handling ------ */
  // set up interrupt signals
  if (-1 == setup_interrupt())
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
  /* ---- end setup signal handling ---- */


  /* ------ setup message queue ------ */
  char *msqFile = "msg_queue.txt";
  system("touch msg_queue.txt");
  int msqKey = get_message_queue_key(msqFile);
  if (-1 == msqKey)
  {
    perror("Failed to get message queue key \n");
    return EXIT_FAILURE;
  }

  msqid = create_message_queue(msqKey);
  if (-1 == msqid)
  {
    perror("Failed to create message queue\n");
    return EXIT_FAILURE;
  }
  /* ---- end setup message queue ---- */

  /* ------ setup shared memory ------ */
  clockShmID = create_shm();
  if (-1 == clockShmID)
  {
    perror("Failed to set up system clock shared memory.\n");
    return EXIT_FAILURE;
  }
  systemClock = (My_Timer *)(shmat(clockShmID, 0, 0));
  set_timer(systemClock, 0, 0);
  /* ---- end setup shared memory ---- */

  /* ------ initialize tables ------ */
  ProcessTable pt;
  initialize_process_table(&pt);
  
  BlockedQueue bq;
  initialize_blocked_queue(&bq);

  /* --- initialize support variables and options --- */
  enum requestFlag request;
  Msg_Buffer rcvBuffer;
  Msg_Buffer sndBuffer;
  My_Timer launchTimer;
  My_Timer printTimer;
  set_timer(&launchTimer, 0, 0);
  set_timer(&printTimer, 0, 0);
  // process count variables
  int currentSimultaneous = 0;
  int terminatedProcesses = 0;
  int launchedProcesses = 0;

  // statistic variables
  int totalRequests = 0;
  
  /* - end initialize support variables and options - */
  logFile = fopen(fileName, "w");
  /* -------------- start main loop ----------------- */
  do
  {
    /* check for blocked processes */
    if (bq.head != bq.tail)
    {
      // if blocked process request can be satisfied
      My_Timer unblockTime = {bq.list[bq.head].unblockSec, bq.list[bq.head].unblockNano};
      if (ta_greater_than_equal_tb(*systemClock, unblockTime))
      {
        // Notify requesting processes request completed
        sndBuffer.mtype = rcvBuffer.pid;
        sndBuffer.message = 1;
        send_message(&sndBuffer);
      }
    }

    /* launch children if possible */
    if (launch_new_process(currentSimultaneous, launchedProcesses, &launchTimer))
    {
      pid_t pid = fork();
      if (0 == pid)
      {
        execlp("./user_process", "./user_process", NULL);
      }
      launchedProcesses += 1;
      currentSimultaneous += 1;
      add_process_to_table(&pt, create_new_process(pid, *systemClock));
    }

    /* check for messages */
    int x = msgrcv(msqid, &rcvBuffer, sizeof(rcvBuffer), getpid(), IPC_NOWAIT);
    

    /* increment timer */
    increment_timer(systemClock, 100);
    print_status_update(logFile, pt, ft, &printTimer);

    if (-1 == x) // no message or an error has occured
    {
      if (errno != ENOMSG)
      { // an error has occured
        perror("oss msgrcv");
        return EXIT_FAILURE;
      }
    }
    else if (0 < x) // message received, proccess message
    {
      totalRequests += 1;
      // get index of process making request
      int ptIndex = find_process_index(pt, rcvBuffer.pid);
      
      // get the resource the process is requesting

      // log request
      
      // is the resource available
      
      // if resource avaiable

      // resource not abvailable

    }

    /* check for terminated children */
    /* non blocking wait */
    int termedProcess = waitpid(-1, NULL, WNOHANG);
    if (0 < termedProcess)
    {
     
      terminatedProcesses += 1;
      if (terminatedProcesses == maxProcesses)
      {
        notTerminated = false;
      }

      int termedIndex = find_process_index(pt, termedProcess);
      pt.process[termedIndex].occupied = 0;
     
      currentSimultaneous -= 1;
      /* increment timer */
      increment_timer(systemClock, 100);
      print_status_update(logFile, pt, ft, &printTimer);
    }
    else if (-1 == termedProcess)
    {
      perror("wait pid error: ");
    }

  } while (notTerminated);
  /* --------------- end main loop ------------------ */

  
  /* --------------- start shutdown ----------------- */
  /* collect remaining messages if any */
  int remainingMessages = msgrcv(msqid, &rcvBuffer, sizeof(rcvBuffer), getpid(), IPC_NOWAIT);
  while (-1 != remainingMessages)
  {
    remainingMessages = msgrcv(msqid, &rcvBuffer, sizeof(rcvBuffer), getpid(), IPC_NOWAIT);
  };
  /* --------- kill Children ---------- */
  for (int i = 0; i < pt.size; i++)
  {
    if (1 == pt.process[i].occupied)
    {
      kill(pt.process[i].pid, SIGTERM);
      waitpid(pt.process[i].pid, NULL, 0);
      remove_process_from_table(&pt, i);
    }
  }

  /* ------ detach message queue ------ */
  if (-1 == msgctl(msqid, IPC_RMID, NULL))
  {
    perror("msgctl: ");
  }
  if (-1 == shmctl(clockShmID, IPC_RMID, NULL))
  {
    perror("shmctl: ");
  }

  /* ------ detach shared memory ------ */
  if (-1 == shmdt(systemClock))
  {
    perror("shmdt: ");
  }

  /* close log file */
  fclose(logFile);
  /* -------------------- end shutdown --------------- */

  return 0;
}

// catch interrupts
static int setup_interrupt(void)
{ /* set up my_handler for SIGPROF */
  struct sigaction act;
  act.sa_handler = my_handler;
  act.sa_flags = 0;
  return (sigemptyset(&act.sa_mask) || sigaction(SIGINT, &act, NULL) || sigaction(SIGPROF, &act, NULL));
}

// set up time for program run time
static int setup_itimer(void)
{ /* set ITIMER_PROF */
  struct itimerval value;
  value.it_interval.tv_sec = _RunTime_;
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
  notTerminated = false;
  errno = errsave;
}

static int create_shm()
{
  int shmid = shmget(_ClockKEY_, sizeof(My_Timer), 0644 | IPC_CREAT);
  if (-1 == shmid)
  {
    perror("shmget failed to create shared memory");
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

static int create_message_queue(key_t key)
{
  int msqid = msgget(key, 0644 | IPC_CREAT);
  if (-1 == msqid)
  {
    perror("failed to create message queue");
  }
  return msqid;
}

static int send_message(Msg_Buffer *buffer)
{
  size_t size = sizeof(Msg_Buffer) - sizeof(long);
  return msgsnd(msqid, buffer, size, 0);
}

int launch_new_process(int cs, int lp, My_Timer *lt)
{
  int launch = 0;
  if (ta_greater_than_equal_tb(*systemClock, *lt))
  {
    if ((cs < maxSimultaneous) && lp < maxProcesses)
    {
      launch = 1;
      add_nanoseconds(lt, (launchInterval * MILLION));
    }
  }
  return launch;
}

void print_status_update(FILE *fd, ProcessTable pt, FrameTable ft, My_Timer *prtm)
{
  if (ta_greater_than_equal_tb(*systemClock, *prtm))
  {
    print_status(fd, pt, ft);
    print_status(stdout, pt, ft);
    printf("next status print: %u:%09d", prtm->sec, prtm->nano);
    add_nanoseconds(prtm, HALF_BILLION);
  }
}

PCB create_new_process(int pid, My_Timer t)
{
  PageTable pgt;
  initialize_process_page_table(&pgt);
  PCB temp = {pid, 1, 0, t.sec, t.nano, 0, 0, pgt};
  return temp;
}

void print_status(FILE *fd, ProcessTable pt, FrameTable ft)
{
  print_process_table(fd, pt);
  for (int i = 0; i < pt.size; i++)
  {
    if (1 == pt.process[i].occupied)
    {
      // print_process_page_table(stdout, pt.process[i]);
      print_process_page_table(fd, pt.process[i].pid, &pt.process[i].page);
    }
  }
  print_frame_table(fd, ft);
}

void print_process_table(FILE *fd, ProcessTable pt)
{

  fprintf(fd, "Process Table:\n");
  fprintf(fd, "| Entry | Occupied |    PID   |  StartS |    StartN    | Blocked |\n");
  char *format = "|%4d   |%5d     |%8d  |%5u    |   %09d  |%5d    |\n";
  for (int i = 0; i < pt.size; i++)
  {
    int occupied = pt.process[i].occupied;
    int pid = pt.process[i].pid;
    unsigned startSec = pt.process[i].startSeconds;
    unsigned startNano = pt.process[i].startNano;
    int blocked = pt.process[i].blocked;
    fprintf(fd, format, i, occupied, pid, startSec, startNano, blocked);
  }
}


void print_usage(const char *name)
{
  fprintf(stderr, "%s %s ", "usage:", name);
  fprintf(stderr, "%s\n", "[-h] [-n proc] [-s simul] [-i intervalInMsToLaunchChildren] [-f logfile]");
  fprintf(stderr, "\t%s\n", "h -- help: prints help and usage information");
  fprintf(stderr, "\t%s\n", "n -- proc: the total number of processes to spawn valid values are 1 - 100.");
  fprintf(stderr, "\t%s\n", "s -- simul: the number of processes to run simultaneously valid values 1 - 18.");
  fprintf(stderr, "\t%s\n", "i -- intervalInMsToLaunchChildren: the minimum amount of time in milliseconds between child processes being launched. Valid values are 0 - 1000");
  fprintf(stderr, "\t%s %s %s\n", "f -- logfile: the path to log file where", name, "output is written in addition to stdout");
  fprintf(stderr, "\t\t%s\n\n", "log file has a path limit of 100 chars.");
  fprintf(stderr, "%s %s ", name, "has a runtime limit of 5 real world seconds. Clock time reported by");
  fprintf(stderr, "%s %s\n\n", name, "is an estimated and not accurate with a real world clock.\n");
}

int assign_parameter(char *s, int *set)
{
  return sscanf(s, "%d", set);
}

int get_options(int argc, char *const argv[], char *cmd_options)
{
  if (2 > argc)
  {
    print_usage(argv[0]);
    return -1;
  }
  char opt;
  int proc_set = 0;
  int simul_set = 0;
  int limit_set = 0;
  int iterval_set = 0;
  int failure = 0;
  int length = 0;
  
  while (-1 != (opt = getopt(argc, argv, cmd_options)))
  {
    switch (opt)
    {
    case 'h':
      break;
    case 'n':
      // create and check for limit of number of processes
      // assign value to proc
      proc_set = assign_parameter(optarg, &maxProcesses);
      // error check
      if ((0 >= proc_set) || (0 > maxProcesses) || (100 < maxProcesses))
      {
        fprintf(stderr, "-n proc - invalid parameter: %s\n", optarg);
        failure = 1;
      }
      break;

    case 's':
      // assign value to simul
      simul_set = assign_parameter(optarg, &maxSimultaneous);
      // error check
      if ((0 >= simul_set) || (0 > maxSimultaneous) || (18 < maxSimultaneous))
      {
        fprintf(stderr, "-s simul - invalid parameter: %s\n", optarg);
        failure = 1;
      }
      break;
    case 'i':
      // assign value to limit
      iterval_set = assign_parameter(optarg, &launchInterval);
      // error check
      if ((0 >= iterval_set) ||
          (0 > launchInterval) ||
          (100000 < launchInterval))
      {
        fprintf(stderr, "-i intervalInMsToLaunchChildren - invalid parameter: %s\n",optarg);
        failure = 1;
      }
      break;

    case 'f':
      length = sscanf(optarg, "%s", fileName);
      if (0 >= length)
      {
        printf("failed to set log file path: %s\n", optarg);
        failure = 1;
      }
      break;

    case '?':
      // invalid option entered
      printf("Invalid option supplied: %c\n", optopt);
      failure = 1;
      break;
    default:
      break;
    }
  }
  if (failure == 0)
  {
    return 0;
  }
  else
  {
    print_usage(argv[0]);
    return -1;
  }
  
}
