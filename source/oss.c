/*
  Author:	Carl Grissom
  Date:	04/20/2024
  Filename:	oss.c

  Description:

*/

#include "oss.h"


enum terminated notTerminated = true;

int main(int argc, char const *argv[])
{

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

  /* --- initialize support variables and options --- */
  Msg_Buffer rcvBuffer;
  Msg_Buffer sndBuffer;
  int totalRequests = 0;
  int totalWrites = 0;
  int totalRequestTime = 0;
  My_Timer nextLaunchTime; 
  set_timer(&nextLaunchTime, 0, 0);
  int currentSimultaneous = 0;
  int terminatedProcesses = 0;

  /* - end initialize support variables and options - */

  printf("starting loop: %u:%09u\n", systemClock->sec, systemClock->nano);
  /* -------------- start main loop ----------------- */
  do
  {

    /* launch children if possible */
    if (launch_new_process())
    {
      pid_t pid = fork();
      if (0 == pid)
      {
        execlp("./user_process", "./user_process", NULL);
      }

      PCB newProcess;
      initialize_new_process(pid, systemClock);
      add_process_to_table(&pt, newProcess);
    }


    /* increment timer */
    increment_timer(systemClock, 10 * MILLION);
    
    printStatusUpdate();

    /* check for messages */
    int x = msgrcv(msqid, &rcvBuffer, sizeof(rcvBuffer), getpid(), IPC_NOWAIT);
    if (-1 == x)
    {
      if (errno != ENOMSG)
      {
        perror("oss msgrcv");
        return EXIT_FAILURE;
      }
    }
    else if (0 < x)
    {

      if (1 == rcvBuffer.rtype)
      {
        // printf("read request received: %d", rcvBuffer.message);
        int page = (rcvBuffer.message) / 1024;
        int offset = (rcvBuffer.message) % 1024;
        char *format = "oss: process %d requesting read of address %d at time %d:%09d\n";
        fprintf(stdout, format, rcvBuffer.pid, rcvBuffer.message, systemClock->sec, systemClock->nano);
      }
      else if (-1 == rcvBuffer.rtype)
      {
        // printf("write request received: %d", rcvBuffer.message);
        int page = -(rcvBuffer.message) / 1024;
        int offset = -(rcvBuffer.message) % 1024;
        char *format = "oss: process %d requesting write of address %d at time %d:%09d\n";
        fprintf(stdout, format, rcvBuffer.pid, rcvBuffer.message, systemClock->sec, systemClock->nano);
      }
      else
      {
        printf("mtype: %ld ", rcvBuffer.mtype);
        printf("pid: %d ", rcvBuffer.pid);
        printf("message: %d ", rcvBuffer.message);
        printf("rtype %d\n", rcvBuffer.rtype);
      }

      sndBuffer.mtype = rcvBuffer.pid;
      sndBuffer.message = 1;
      send_message(&sndBuffer);
    }

    /* check for terminated children */
    /* non blocking wait */
    int termedProcess = waitpid(-1, NULL, WNOHANG);
    if (0 < termedProcess)
    {
      char *format = "process %d terminated at time %d:%09d releasing memory\n";
      fprintf(stdout, format, termedProcess, systemClock->sec, systemClock->nano);
      notTerminated = false;
      break;
      /* remove terminated process from page table */
    }
    else if (-1 == termedProcess)
    {
      perror("wait pid error: ");
    }

  } while (notTerminated);
  /* --------------- end main loop ------------------ */

  printf("starting shutdown\n");
  /* --------------- start shutdown ----------------- */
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
  // fclose(logFile);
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

int launch_new_process(int cs, int lp) {
  int launch = 0;
  static My_Timer nextLaunch = {0};
  if (ta_greater_than_equal_tb(nextLaunch, *systemClock)) {
    if ((cs < maxSimultaneous) && lp < maxProcesses){
      launch = 1;
    }
  }
  add_nanoseconds(&nextLaunch, launchInterval);
  return launch;
}

void print_status_update(FILE* fd, ProcessTable pt, FrameTable ft){
  static int previousNano = 0;
  int printStatus;
  if ((previousNano < systemClock->nano) ) {
    printStatus = 1;
  } else if ((previousNano < HALF_BILLION) && (systemClock->nano > HALF_BILLION) ){
    printStatus = 1; 
  } else if (HALF_BILLION == systemClock->nano) {
    printStatus = 1;
  } else {
    printStatus = 0;
  }
  if (printStatus) {
    print_process_table(stdout, pt);
    print_process_table(fd, pt);

    for (int i = 0; i < pt.size; i++) {
      if (1 == pt.process[i].occupied) {
        fprintf(fd, "process %ld page table: ");
        print_process_page_table(stdout, pt.process[i].page);
        fprintf(stdout, "process %ld page table: ");
        print_process_page_table(fd, pt.process[i].page);
      }
    }

    print_frame_table(fd, ft);
    print_frame_table(stdout, ft);
  }
}

void print_process_page_table(FILE* fd, PageTable pgt){
  
  for (int i = 0; i < pgt.size; i++) {
    fprintf(fd, "|%.5d", pgt.page[i]);
  } 
  fprintf(fd, "|\n");
}
