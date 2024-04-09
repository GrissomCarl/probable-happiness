/*
  Author:	Carl Grissom
  Date:	04/9/2024
  Filename:	interrrupt_handler.c

  Description: moving interrupt handling to own file

*/

#include "interrupt_handle.h"

// catch interrupts
static int oss_setup_interrupt(void)
{ /* set up myhandler for SIGPROF */
  struct sigaction act;
  act.sa_handler = my_handler;
  act.sa_flags = 0;
  return (sigemptyset(&act.sa_mask) || sigaction(SIGINT, &act, NULL) || sigaction(SIGPROF, &act, NULL));
}

static int user_process_setup_interrupt(void)
{ /* set up myhandler for SIGPROF */
  struct sigaction act;
  act.sa_handler = my_handler;
  act.sa_flags = 0;
  return (sigemptyset(&act.sa_mask) || sigaction(SIGTERM, &act, NULL));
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
  extern int interrupted;
  // handler will end loop
  int errsave;
  errsave = errno;
  interrupted = 1;
  errno = errsave;
}
