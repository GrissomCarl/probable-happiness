/*
  Author:	Carl Grissom
  Date:	04/20/2024
  Filename:	user_process.c

  Description:

*/

#include "user_process.h"

int main(int argc, char const *argv[])
{
  srand(getpid());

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
  char *msqFile = "msg_queue.txt";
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
  Msg_Buffer sndBuffer;
  Msg_Buffer rcvBuffer;
  int requestCount = 0;
  int checkTermination = requests_before_term_check();
  sndBuffer.mtype = getppid();
  sndBuffer.pid = getpid();
  My_Timer requestTime;
  My_Timer responseTime;
  unsigned long requestWaitTime = 0;

  char logFileName[25];
  int logFileNameSize = sprintf(logFileName, "process_%d_log", getpid());
  logFile = fopen(logFileName, "w+");


  fprintf(logFile, "termination check after %d requests\n", checkTermination);
  /* main loop */
  do
  {
    /* generate memory request */
    int request = getRequest();
    int requestType = determineReadWrite();
    requestTime = copy_timer(*systemClock);
    writeLogRequest(requestType, request, requestTime);

    /* send request to oss */
    sndBuffer.message = request;
    sndBuffer.rtype = requestType;
    send_message(&sndBuffer);

    /* wait for response */
    int rcvStatus = msgrcv(msqid, &rcvBuffer, sizeof(Msg_Buffer), getpid(), 0);
    responseTime = copy_timer(*systemClock);
    writeLogResponse(request, responseTime);
    requestCount += 1;
    requestWaitTime += timer_diff_in_nano(responseTime, requestTime);

    /* check for termination */
    if (requestCount == checkTermination)
    {
      int termChoice = going_to_terminate();
      if (1 == termChoice)
      {
        fprintf(logFile, "request count: %d ... terminating\n", requestCount);
        state = terminated;
      } else {
        checkTermination += requests_before_term_check();
        fprintf(logFile, "request count: %d ... next check after %d\n", requestCount, checkTermination);
      }
    }

  } while (state == running);
  /* end main loop */

  writeLogRequestStats(requestCount, requestWaitTime);
  fclose(logFile);

  /* detach shared memory */
  if (-1 == shmdt(systemClock)) {
    perror("shmdt failed to detach system clock\n");
  }

  return 0;
}

static void my_handler(int s)
{
  // handler will end loop
  int errsave;
  errsave = errno;
  if (-1 == shmdt(systemClock))
  {
    perror("shmdt failed to detach clock during SIGTERM\n");
  }
  fclose(logFile);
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
  size_t size = sizeof(Msg_Buffer) - sizeof(buffer->mtype);
  return msgsnd(msqid, buffer, size, 0);
}

static int attach_shm()
{
  int shmid = shmget(_ClockKEY_, sizeof(My_Timer), 0644);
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

static void logRequest(FILE *fd, int requestType, int request, My_Timer currentTime) {
  if (0 < requestType) {
    char *format = "process %d: requesting read address %06d at time %u:%09u\n";
    fprintf(fd, format, getpid(), request, currentTime.sec, currentTime.nano);
  } else {
    char *format = "process %d: requesting write address %06d at time %u:%09u\n";
    fprintf(fd, format, getpid(), (request), currentTime.sec, currentTime.nano);
   }
}

static void logResponse(FILE* fd, int request, My_Timer currentTime){
  if (0 < request) {
    char *format = "process %d: read address %06d request granted at time %u:%09u\n";
    fprintf(fd, format, getpid(), request, currentTime.sec, currentTime.nano);
  } else {
    char *format = "process %d: write address %06d request granted at time %u:%09u\n";
    fprintf(fd, format, getpid(), -(request), currentTime.sec, currentTime.nano);
   }
}

static void logRequestStats(FILE* fd, int requestCount, int requestWaitTime){
  int waitSeconds = (requestWaitTime) / BILLION;
  int waitNano = (requestWaitTime) % BILLION;
  double avgWait = ((double)requestWaitTime/(double)requestCount);
  fprintf(fd, "process %d: made %d memory requests ", getpid(), requestCount); 
  fprintf(fd, "with a total wait time of %d:%09d\n", waitSeconds, waitNano);
  fprintf(fd, "Avg wait for request %.3f nanoseconds\n", avgWait);
}

static void writeLogResponse(int request, My_Timer currentTime)
{
  logResponse(logFile, request, currentTime);
  //logResponse(stdout, request, currentTime);

}

static void writeLogRequest(int requestType, int request, My_Timer currentTime)
{
  logRequest(logFile, requestType, request, currentTime);
  //logRequest(stdout, requestType, request, currentTime);
}

static void writeLogRequestStats(int requestCount, int requestWaitTime)
{
  logRequestStats(logFile, requestCount, requestWaitTime);
  //logRequestStats(stdout, requestCount, requestWaitTime);
}

static void log_termination(FILE * fd, My_Timer currentTime) {
  char *format = "process %d: terminating at %u:%09u\n";
  fprintf(fd, format, getpid(), currentTime.sec, currentTime.nano);
}

static void write_log_termination(My_Timer currentTime) {
  log_termination(logFile, currentTime);
  //log_termination(stdout, currentTime);
}

static int getRequest()
{

  int page = getPage();
  int offset = getOffset();
  int request = ((page * 1024) + offset);
  return request;
}

static int going_to_terminate()
{
  int termination = getRandom(0, 10);
  printf("%d\n", termination);
  if (termination < 7 ) {
    termination = 0;
  } else {
    termination = 1;
  }
  printf("%d\n", termination);
  return termination;
}

static int requests_before_term_check()
{
  int numRequests = getRandom(900, 1101);
  return numRequests;
}

static int getPage()
{
  int page = getRandom(0, 64);
  return page;
}

static int getOffset()
{
  int offset = getRandom(0, 1024);
  return offset;
}

static int determineReadWrite()
{
  int type;
  int temp = getRandom(0, 100);
  if (temp > 20)
  {
    type = 1;
  }
  else
  {
    type = -1;
  }
  return type;
}

static int getRandom(int min, int max)
{
  // returns a random number between min and max
  int randValue = rand();

  return ((randValue % (max - min)) + min);
}

void test()
{
  int pages[64] = {0};
  int offset[1024] = {0};
  int reads = 0;
  int writes = 0;

  for (int i = 0; i < 63000; i++)
  {
    int temp = getPage();
    pages[temp] += 1;
  }

  for (int i = 0; i < 1023000; i++)
  {
    int temp = getOffset();
    offset[temp] += 1;
  }

  for (int i = 0; i < 1000; i++)
  {
    int temp = determineReadWrite();
    if (1 == temp)
    {
      reads += 1;
    }
    else
    {
      writes += 1;
    }
  }

  printf("reads: %d\nwrites: %d\n", reads, writes);

  int pagesSum = pages[0];
  int pagesMin = pages[0];
  int pagesMax = pages[0];

  for (int i = 1; i < 64; i++)
  {
    if (pagesMin > pages[i])
    {
      pagesMin = pages[i];
    }
    if (pagesMax < pages[i])
    {
      pagesMax = pages[i];
    }
    pagesSum += pages[i];
  }
  int pageAvg = pagesSum / 64;
  printf("pages min: %d\npagesMax: %d\npagesAvg: %d\n", pagesMin, pagesMax, pageAvg);

  int offsetSum = 0;
  int offsetMin = offset[0];
  int offsetMax = offset[0];

  for (int i = 1; i < 1024; i++)
  {
    if (offsetMin > offset[i])
    {
      offsetMin = offset[i];
    }
    if (offsetMax < offset[i])
    {
      offsetMax = offset[i];
    }
    offsetSum += offset[i];
  }
  int offsetAvg = offsetSum / 1023;
  printf("offset min: %d\noffset Max: %d\noffset Avg: %d\n", offsetMin, offsetMax, offsetAvg);

}
