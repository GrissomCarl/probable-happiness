/*
  Author:	Carl Grissom
  Date:	04/03/2024
  Filename:	user_process.c

  Description: user process created by oss requests and releases maxResourcesList form
  oss.

*/

#include "user_process.h"

int termination = 0;

int main(int argc, char const *argv[])
{
  printf("up: user process started\n");
  srand(getpid());

  // set up interrupt signals
  if (-1 == user_process_setup_interrupt())
  {
    perror("Failed to setup handler for SIGPROF");
    return EXIT_FAILURE;
  }

  // connect to sys clock shm
  int clkShmId = attach_shm(CLKSHMKEY, sizeof(My_Timer));
  if (-1 == clkShmId)
  {
    printf("failed to attach sysClock\n");
    return EXIT_FAILURE;
  }

  // attach sys clock shm
  My_Timer *sysClock = (My_Timer *)(shmat(clkShmId, 0, 0));

  // connect to sys resource shm
  int resShmId = attach_shm(RESSHMKEY, sizeof(Allocation_Table));
  if (-1 == resShmId)
  {
    printf("failed to attach max resource list\n");
    return EXIT_FAILURE;
  }

  // attach resource list
  Allocation_Table *maxResourcesList = (Allocation_Table *)(shmat(resShmId, 0, 0));

  // set up message queue
  char *fp = "msq_queue.txt";
  key_t key = get_message_queue_key(fp);
  if (-1 == key)
  {
    printf("failed to get msq key\n");
    return EXIT_FAILURE;
  }
  int msqid = attach_message_queue(key);
  if (-1 == msqid)
  {
    printf("failed to get msqid\n");
    return EXIT_FAILURE;
  }

  Msg_Buffer sndBuffer;
  Msg_Buffer rcvBuffer;

  My_Timer currentTime = copy_timer(currentTime);
  // set random termination timer
  My_Timer terminationCheck = copy_timer(currentTime);
  add_seconds(&terminationCheck, 1);

  // get random request time within bound
  unsigned requestBound = get_random(0, bound);
  // get the current time
  My_Timer requestTimer = copy_timer(currentTime);
  // add the request time to current time to get next request time
  add_nanoseconds(&requestTimer, (unsigned long)requestBound);
  int resourcesAllocated = 0;
  Allocation_Table resourcesAcquired;
  initialize_empty_allocation_table(&resourcesAcquired);

  int maxAvailableResources = 0;
  for (int i = 0; i < maxResourcesList->size; i++)
  {
    maxAvailableResources += maxResourcesList->max[i];
  }

  sndBuffer.mtype = getppid();
  printf("up: starting main loop\n");
  /*-------------main loop construction -----------------------------------------*/
 
  int contactParent = 0;
  do
  {
    currentTime = copy_timer(currentTime);
    printf("up: %u:%09u\n", currentTime.sec, currentTime.nano);
    int requestedResource = request_random_resource(resourcesAcquired, *maxResourcesList);
    int releasedResource = release_random_resource(resourcesAcquired);
    int state = -1;
    int terminationRoll = get_random(0, 100);
    int requestRoll = get_random(0, 100);
    int nextRequestBoundRoll = get_random(0, bound);

    // termination check
    if (ta_greater_than_equal_tb(terminationCheck, currentTime))
    { // time to check for termination
      if (terminateChance >= terminationRoll)
      {
        termination = 1;
        printf("self termination: %u:%09u\n", currentTime.sec, currentTime.nano);
        break;
      }
      else
      {
        add_nanoseconds(&terminationCheck, termCheckIncrement);
        // time to request or release
        contactParent = 1;
      }
    }

    if (ta_greater_than_equal_tb(requestTimer, currentTime) || contactParent)
    {
      if (0 == resourcesAllocated)
      { // we dont hold any resources, request a resource
        printf("no maxResourcesList, requesting resource:\n");
        state = 1;
      }
      else if (maxAvailableResources == resourcesAllocated)
      {
        // we hold all the resources, release a resource
        printf("all maxResourcesList allocated releasing resource\n");
        state = 0;
      }
      // we can request or
      else if (requestBound >= requestRoll)
      { // we are requesting a new resource
        // request resource
        printf("requesting resource:\n");
        state = 1;
      }
      else
      { // we are not requesting so we are releasing a resource
        // release resource
        printf("releasing resource:\n");
        state = 0;
      }
      add_nanoseconds(&requestTimer, nextRequestBoundRoll);
    }
    if (1 == state)
    {
      sndBuffer.message = requestedResource;
      send_message(msqid, &sndBuffer);
      int rcv = msgrcv(msqid, &rcvBuffer, sizeof(Msg_Buffer), getpid(), 0);
      resourcesAcquired.max[requestedResource]++;
      resourcesAllocated++;
      state = -1;
    }
    else if (0 == state)
    {
      sndBuffer.message = -(releasedResource);
      send_message(msqid, &sndBuffer);
      resourcesAcquired.max[releasedResource]--;
      resourcesAllocated--;
      state = -1;
    }
    else
    {
      ;
    }

  } while (!termination);

  /*-------------end loop construction -----------------------------------------*/

  // detached shared memory
  if (-1 == shmdt(sysClock))
  {
    perror("shmdt failed to detach clock shared memory");
  }

  if (-1 == shmdt(maxResourcesList))
  {
    perror("shmdt failed to detach resource shared memory");
  }

  return 0;
}

static int user_process_setup_interrupt(void)
{ /* set up myhandler for SIGPROF */
  struct sigaction act;
  act.sa_handler = my_handler;
  act.sa_flags = 0;
  return (sigemptyset(&act.sa_mask) || sigaction(SIGTERM, &act, NULL));
}

// signal handler handler
static void my_handler(int s)
{
  // handler will end loop
  int errsave;
  errsave = errno;
  termination = 1;
  errno = errsave;
}

int request_random_resource(Allocation_Table held, Allocation_Table max)
{
  int available = 0;
  int request = -1;
  for (int i = 0; i < held.size; i++)
  {
    request = (int)get_random(0, held.size);
    if (max.max[i] > held.max[request])
    {
      available = 1;
      break;
    }
  }
  return request;
}

int release_random_resource(Allocation_Table held)
{
  int available = 0;
  int release = -1;
  for (int i = 0; i < held.size; i++)
  {
    release = (int)get_random(0, held.size);
    if (0 < held.max[release])
    {
      available = 1;
      break;
    }
  }
  return release;
}
