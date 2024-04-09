/*
  Author:	Carl Grissom
  Date:	04/9/2024
  Filename:	interrrupt_handler.h

  Description: moving interrupt handling to own file

*/

#ifndef INTERRUPT_HANDLER_H
#define INTERRUPT_HANDLER_H

#include <errno.h>
#include <signal.h>
#include <sys/wait.h>

static int oss_setup_interrupt(void);
static int user_process_setup_interrupt(void);
static int setup_itimer(void);
static void my_handler(int s);

#endif