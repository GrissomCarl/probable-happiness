/*
  Author:	Carl Grissom
  Date:	04/03/2024
  Filename:	user_process.c

  Description: user process created by oss requests and releases resources form
  oss.

*/


#include "user_process.h"

int main(int argc, char const *argv[])
{
  printf("user process started");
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
    return EXIT_FAILURE;
  }

  // attach sys clock shm
  My_Timer *sysClock = (My_Timer *)(shmat(clkShmId, 0, 0));

  // connect to sys resource shm
  int resShmId = attach_shm(RESSHMKEY, sizeof(Allocation_Table));
  if (-1 == resShmId)
  {
    return EXIT_FAILURE;
  }

  // attach resource list
  Allocation_Table *resources = (Allocation_Table *)(shmat(resShmId, 0, 0));

  // set up message queue
  char *fp = "msq_queue.txt";
  key_t key = get_message_queue_key(fp);
  if (-1 == key)
  {
    return EXIT_FAILURE;
  }
  int msqid = attach_message_queue(key);
  if (-1 == msqid)
  {
    return EXIT_FAILURE;
  }

  Msg_Buffer *sndBuffer;
  Msg_Buffer *rcvBuffer;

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
  Allocation_Table resourcesLeft = copy_allocation_table(*resources);

  int maxAvailableResources;
/*-------------main loop construction -----------------------------------------*/
int termination = 0;
do 
  {
    currentTime = copy_timer(currentTime);
    // termination check
    if (ta_greater_than_equal_tb(terminationCheck, currentTime))
    { // time to check for termination
      if (terminateChance >= get_random(1, 100))
      {
        termination = 1;
        sndBuffer->message = -1;
        printf("self termination: %u:%09u\n", currentTime.sec, currentTime.nano);
      }
      else if (0 == resourcesAllocated)
      { // we dont hold any resources make request
        printf("no resources, requesting resource:");
        sndBuffer->message = request_random_resource(resourcesLeft);
      
      }else if (maxAvailableResources == resourcesAllocated) {
        printf("all resources allocated releasing resource\n");
        sndBuffer->message = release_random_resource(resourcesLeft);
      }
      // we do have resources check if we are making a request
      else if (requestBound >= get_random(0, 100))
      { // we are requesting a new resource
        // request resource
        printf("requesting resource:");
        sndBuffer->message = request_random_resource(resourcesLeft);
      }
      else
      { // we are not requesting so we are releasing a resource
        // release resource
        printf("releasing resource:");
        sndBuffer->message = release_random_resource(resourcesLeft);
      }
      add_nanoseconds(&terminationCheck, termCheckIncrement);
      add_nanoseconds(&requestTimer, (unsigned long)get_random(0, bound));
      
      send_message(msqid, sndBuffer);
      int rcv = msgrcv(msqid, &rcvBuffer, sizeof(Msg_Buffer), getpid(), 0);
      if (0 > sndBuffer->message) {
        resourcesLeft.max[(-(sndBuffer->message) - 'a')]++;
        resourcesAllocated--;
      } else {
        resourcesLeft.max[(sndBuffer->message) - 'a']--;
        resourcesAllocated++;
      }
    }
    
    if (ta_greater_than_equal_tb(requestTimer, currentTime))
    {
      if (0 == resourcesAllocated)
      { // we dont hold any resources make request
        printf("no resources, requesting resource:");
        sndBuffer->message = request_random_resource(resourcesLeft);
      
      }else if (maxAvailableResources == resourcesAllocated) {
        printf("all resources allocated releasing resource\n");
        
      }
      // we do have resources check if we are making a request
      else if (requestBound >= get_random(0, 100))
      { // we are requesting a new resource

        // request resource
        printf("requesting resource:");
        sndBuffer->message = request_random_resource(resourcesLeft);
      }
      else
      { // we are not requesting so we are releasing a resource
        // release resource
        printf("releasing resource:");
        sndBuffer->message = release_random_resource(resourcesLeft);
      }
      requestBound = get_random(0, bound);
      add_nanoseconds(&requestTimer, (unsigned long)requestBound);
      
        send_message(msqid, sndBuffer);
      int rcv = msgrcv(msqid, &rcvBuffer, sizeof(Msg_Buffer), getpid(), 0);
      if (0 > sndBuffer->message) {
        resourcesLeft.max[(-(sndBuffer->message) - 'a')]++;
        resourcesAllocated--;
      } else {
        resourcesLeft.max[(sndBuffer->message) - 'a']--;
        resourcesAllocated++;
      }
    }

  } while (!termination);

/*-------------end loop construction -----------------------------------------*/
  
  // detached shared memory
  if (-1 == shmdt(sysClock))
  {
    perror("shmdt failed to detach clock shared memory");
  }

  if (-1 == shmdt(resources))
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
  extern int interrupted;
  // handler will end loop
  int errsave;
  errsave = errno;
  interrupted = 1;
  errno = errsave;
}


/* 
void main_loop()
{
  
} // end while
 */


int request_random_resource(Allocation_Table a) {
  int available = 0;
  int request = -1;
  do {
    request = (int)get_random(0, a.size);
    if (1 < a.max[request]) {
      available = 1;
      break;
    }
  } while (!available);
  
  return (request + (int)'a');
}


int release_random_resource(Allocation_Table a) {
  int available = 0;
  int release = -1;
  do {
    release = (int)get_random(0, a.size);
    if (20 > a.max[release]) {
      available = 1;
      break;
    }
  } while (!available);
  
  return -(release + (int)'a');
}


