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
  int resShmId = attach_shm(RESSHMKEY, sizeof(Max_Allocation_Table));
  if (-1 == resShmId)
  {
    return EXIT_FAILURE;
  }

  // attach resource list
  Max_Allocation_Table *resources = (Max_Allocation_Table *)(shmat(resShmId, 0, 0));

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

  // set random termination timer
  My_Timer terminationCheck = copy_timer(*sysClock);
  add_seconds(&terminationCheck, 1);

  // get random request time within bound
  unsigned requestBound = get_random(0, bound);
  // get the current time
  My_Timer requestTimer = copy_timer(*sysClock);
  // add the request time to current time to get next request time
  add_nanoseconds(&requestTimer, (unsigned long)requestBound);
  int resourcesAllocated = 0;

  printf("sys clock: %u%09u\n", sysClock->sec, sysClock->nano);
  printf("request timer: %u%09u\n", requestTimer.sec, requestTimer.nano);
  print_max_allocation_table(*resources);  

  printf("sys clock: %u%09u\n", sysClock->sec, sysClock->nano);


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
  while (1)
  {

    // termination check
    if (ta_greater_than_equal_tb(terminationCheck, *sysClock))
    { // time to check for termination
      if (terminateChance >= get_random(1, 100))
      {
        // send termination message to oss
      }
      else if (0 == resourcesAllocated)
      { // we dont hold any resources make request
        // request resource
      }
      // we do have resources check if we are making a request
      else if (requestBound >= get_random(0, 100))
      { // we are requesting a new resource

        // request resource
      }
      else
      { // we are not requesting so we are releasing a resource
        // release resource
        ;;
      }
      add_nanoseconds(&terminationCheck, termCheckIncrement);
    }
    else if (ta_greater_than_equal_tb(requestTimer, *sysClock))
    {
      // if it is time to make a request
      // if resources == 0
      // get random resource to select

      if (0 == resourcesAllocated)
      { // we dont hold any resources make request
        // request resource
      }
      // we do have resources check if we are making a request
      else if (requestBound >= get_random(0, 100))
      { // we are requesting a new resource

        // request resource
      }
      else
      { // we are not requesting so we are releasing a resource
        // release resource
      }
      // if requesting resource not already all acquired
      // request resource
      // else
      // request next available resource
      // randomly select resource
      // send the request
      // check request or release
      // send message
      // wait response
    }
  }

} // end while
 */