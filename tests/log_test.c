/*
  Author:	Carl Grissom
  Date:	03/29/2024
  Filename:	log_test.c

  Description: test driver for log messages

*/

#include <stdio.h>
#include <stdlib.h>

#include "../oss.h"
#include "../process_table.h"
#include "../clock.h"
#include "../log_messages.h"

int main(int argc, char *argv[])
{
  int tableLength = 10;
  FILE* fd = fopen("testLogMessages.txt", "w+");
  SysClock testClock;
  set_clock(&testClock, 0, 0);
  PCB processTable[tableLength];
  initialize_process_table(processTable, tableLength);
  log_process_generation_message(fd, getpid(), 0, testClock, argv[0]);
  log_send_message(fd, getpid(), testClock, argv[0]);
  log_receive_message(fd, getpid(), MILLION, argv[0]);
  log_termination_message(fd, getpid(), argv[0]);
  log_dispatched_process_message(fd, getpid(), 0, testClock, argv[0]);
  log_dispatch_time_message(fd, MILLION, argv[0]);
  print_status(fd, testClock, argv[0]);
  print_process_table(fd, processTable, tableLength);

  char * format = "line: %d\n";
  for (int i = 0; i < 10000; i++) {
    lfprintf(fd, format, i);
  }

  return 0;
}
