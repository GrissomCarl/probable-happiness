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
  FrameTable ft;
  initialize_frame_table(&ft);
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
  int totalWrites = 0;
  int totalReads = 0;
  int totalErrors = 0;
  int totalFaults = 0;

  /* - end initialize support variables and options - */
  logFile = fopen(fileName, "w");
  /* -------------- start main loop ----------------- */
  do
  {
    /* check for blocked processes */
    if (bq.head != bq.tail)
    {
      if (maxSimultaneous == (bq.tail - bq.head))
      {
        My_Timer unblockTime = {bq.list[bq.head].unblockSec, bq.list[bq.head].unblockNano};
        int blockIncrement = timer_diff_in_nano(unblockTime, *systemClock);
        increment_timer(systemClock, blockIncrement);
        print_status_update(logFile, pt, ft, &printTimer);
      }
      // if blocked process request can be satisfied

      My_Timer unblockTime = {bq.list[bq.head].unblockSec, bq.list[bq.head].unblockNano};
      if (ta_greater_than_equal_tb(*systemClock, unblockTime))
      {

        int rpIndex = bq.list[bq.head].index;
        int rpPage = (bq.list[bq.head].address) / 1024;
        int rpAddress = bq.list[bq.head].address;
        int rpPID = pt.process[rpIndex].pid;

        /* Frame management scheme */
        int swapableFrame = 0;
        for (int i = 0; i < ft.size; i++)
        {
          int index = ft.nextFrame;
          if (1 == ft.page[index].scBit)
          {
            ft.page[index].scBit = 0;
          }
          else
          {
            swapableFrame = (ft.nextFrame + i) % ft.size;
            break;
          }
        }
        ft.nextFrame = (swapableFrame + 1) % ft.size;

        // update process page being swaped out page table
        int swpIndex = find_process_index(pt, ft.page[swapableFrame].id);
        for (int i = 0; i < 64; i++) {
          if ( swapableFrame == pt.process[swpIndex].page.page[i]){
            pt.process[swpIndex].page.page[i] = -1;
          }
        }

        // log frame swap
        char *format_9 = "%s: Clearing Frame %d and swapping in process %d page %d\n";
        fprintf(stdout, format_9, argv[0], swapableFrame, rpPID, rpPage);
        fprintf(logFile, format_9, argv[0], swapableFrame, rpPID, rpPage);

        // if write request log write has happened
        if (bq.list[bq.head].request == p_read)
        {
          // if read log data ready
          char *format_10 = "%s: Address %d in Frame %d, giving data to process %d at time %u:%.09u\n";
          fprintf(stdout, format_10, argv[0], rpAddress, swapableFrame, rpPID, systemClock->sec, systemClock->nano);
          fprintf(logFile, format_10, argv[0], rpAddress, swapableFrame, rpPID, systemClock->sec, systemClock->nano);
        }
        else
        {
          char *format_6 = "%s: Address %d in Frame %d, writing data to frame at time %u:%.09u\n";
          fprintf(stdout, format_6, argv[0], rpAddress, swapableFrame, rpPID, systemClock->sec, systemClock->nano);
          fprintf(logFile, format_6, argv[0], rpAddress, swapableFrame, rpPID, systemClock->sec, systemClock->nano);

          char *format_7 = "%s: Indicating to process %d that write has happened to address %d\n";
          fprintf(stdout, format_7, argv[0], rpPID, rpAddress);
          fprintf(logFile, format_7, argv[0], rpPID, rpAddress);

          char *format_8 = "Dirty bit of frame %d set\n";
          fprintf(stdout, format_8, swapableFrame);
          fprintf(logFile, format_8, swapableFrame);
        }

        
        // update frame table
        // mark dirty bit if write, clear if read
        if (bq.list[bq.head].request == p_write)
        {
          ft.page[swapableFrame].dirtyBit = 1;
        }
        else
        {
          ft.page[swapableFrame].dirtyBit = 0;
        }
        ft.page[swapableFrame].occupied = 1;
        ft.page[swapableFrame].id = rpPID;
        ft.page[swapableFrame].scBit = 1;
        pt.process[rpIndex].page.page[rpPage] = swapableFrame;
        bq.head = (bq.head + 1) % bq.size;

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
      PCB newProcess = create_new_process(pid, *systemClock);
      add_process_to_table(&pt, newProcess);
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
      // get the page the process is requesting
      int page = (int)(rcvBuffer.message / 1024);
      // check the frame table for the page
      int ftIndex = pt.process[ptIndex].page.page[page];

      // set request type
      if (1 == rcvBuffer.rtype)
      {
        request = p_read;
        totalReads += 1;
      }
      else if (-1 == rcvBuffer.rtype)
      {
        request = p_write;
        totalWrites += 1;
      }
      else
      {
        request = p_error;
        totalErrors += 1;
      }

      // log request
      if (p_read == request)
      {
        char *format_1 = "%s: process %d requesting read of address %d at time %u:%.09u\n";
        fprintf(stdout, format_1, argv[0], rcvBuffer.pid, rcvBuffer.message, systemClock->sec, systemClock->nano);
        fprintf(logFile, format_1, argv[0], rcvBuffer.pid, rcvBuffer.message, systemClock->sec, systemClock->nano);
      }
      else if (p_write == request)
      {
        // log write request
        char *format_4 = "%s: process %d requesting write of address %d at time %d:%09d\n";
        fprintf(stdout, format_4, argv[0], rcvBuffer.pid, rcvBuffer.message, systemClock->sec, systemClock->nano);
        fprintf(logFile, format_4, argv[0], rcvBuffer.pid, rcvBuffer.message, systemClock->sec, systemClock->nano);
      }
      else // log error
      {
        char *format_9 = "Error: mtype: %ld, pid: %d, rtype: %d, message: %d\n";
        fprintf(stdout, format_9, rcvBuffer.mtype, rcvBuffer.pid, rcvBuffer.rtype, rcvBuffer.message);
        fprintf(logFile, format_9, rcvBuffer.mtype, rcvBuffer.pid, rcvBuffer.rtype, rcvBuffer.message);
      }

      // Is the address in memory
      if (-1 != ftIndex)
      {
        // log successful request
        if (request == p_read)
        {
          char *format_3 = "%s: Address %d in Frame %d, giving data to process %d at time %u:%.09u\n";
          fprintf(stdout, format_3, argv[0], rcvBuffer.message, ftIndex, rcvBuffer.pid, systemClock->sec, systemClock->nano);
          fprintf(logFile, format_3, argv[0], rcvBuffer.message, ftIndex, rcvBuffer.pid, systemClock->sec, systemClock->nano);
        }
        else if (request == p_write)
        {
          char *format_6 = "%s: Address %d in Frame %d, writing data to frame at time %u:%.09u\n";
          fprintf(stdout, format_6, argv[0], rcvBuffer.message, ftIndex, systemClock->sec, systemClock->nano);
          fprintf(logFile, format_6, argv[0], rcvBuffer.message, ftIndex, systemClock->sec, systemClock->nano);

          char *format_7 = "%s: Indicating to process %ld that write has happened to address %d\n";
          fprintf(stdout, format_7, argv[0], rcvBuffer.pid, rcvBuffer.message);
          fprintf(logFile, format_7, argv[0], rcvBuffer.pid, rcvBuffer.message);

          char *format_8 = "Dirty bit of frame %d set\n";
          fprintf(stdout, format_8, ftIndex);
          fprintf(logFile, format_8, ftIndex);
        }
        // mark dirty bit if write
        if (request == p_write)
        {
          ft.page[ftIndex].dirtyBit = 1;
        }
        /* increment timer */
        // send response to requesting process
        sndBuffer.mtype = rcvBuffer.pid;
        sndBuffer.message = 1;
        send_message(&sndBuffer);
      }
      else
      { // Address in not in memory, block until
        // log pagefault
        totalFaults += 1;
        char *format_2 = "%s: Address %d is not in Frame, pagefault\n";
        fprintf(stdout, format_2, argv[0], rcvBuffer.message);
        fprintf(logFile, format_2, argv[0], rcvBuffer.message);
        My_Timer tempUnblockTime = {systemClock->sec, systemClock->nano};
        add_nanoseconds(&tempUnblockTime, (14 * MILLION));

        BlockedProcess tempBP;
        tempBP.index = ptIndex;
        tempBP.address = rcvBuffer.message;
        tempBP.unblockSec = tempUnblockTime.sec;
        tempBP.unblockNano = tempUnblockTime.nano;
        if (request == p_read)
        {
          tempBP.request = 1;
        }
        else if (request == p_write)
        {
          tempBP.request = -1;
        }

        // add process to blocked queue
        bq.list[bq.tail] = tempBP;
        bq.tail = (bq.tail + 1) % bq.size;
      }
    }

    /* check for terminated children */
    /* non blocking wait */
    int termedProcess = waitpid(-1, NULL, WNOHANG);
    if (0 < termedProcess)
    {
      char *format = "process %d terminated at time %d:%09d releasing memory\n";
      fprintf(stdout, format, termedProcess, systemClock->sec, systemClock->nano);
      fprintf(logFile, format, termedProcess, systemClock->sec, systemClock->nano);

      terminatedProcesses += 1;
      if (terminatedProcesses == maxProcesses)
      {
        notTerminated = false;
      }

      int termedIndex = find_process_index(pt, termedProcess);
      pt.process[termedIndex].occupied = 0;
      /* remove terminated process from page table */
      for (int i = 0; i < pt.process[termedIndex].page.size; i++)
      {
        int temp = pt.process[termedIndex].page.page[i];
        if (-1 != temp)
        {
          ft.page[temp].occupied = 0;
          ft.page[temp].dirtyBit = 0;
          ft.page[temp].scBit = 0;
        }
        pt.process[termedIndex].page.page[i] = -1;
      }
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

  print_status(stdout, pt, ft);
  fprintf(stdout, "Run time: %u:%09d\n", systemClock->sec, systemClock->nano);
  fprintf(stdout, "Total Requests: %d\n", totalRequests);
  //fprintf(stdout, "Total Reads: %d\n", totalReads);
  //fprintf(stdout, "Total Writes: %d\n", totalWrites);
  //fprintf(stdout, "Total Errors: %d\n", totalErrors);
  fprintf(stdout, "Total Faults: %d\n", totalFaults);
  fprintf(stdout, "Faults Per Access: %f\n", (double)(totalFaults) / (double)(totalRequests));
  fprintf(stdout, "Processes remaining: %d\n", (maxProcesses - terminatedProcesses));

  float accessPerSecond = ((float)(totalRequests) / (double)(timer_in_nanoseconds(*systemClock))) * BILLION;

  fprintf(stdout, "Memory Accesses per Second: %f\n", accessPerSecond);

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
  PCB temp = {pid, 1, 0, t.sec, t.nano, pgt};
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
