/*
  Author:	Carl Grissom

  Date:	03/29/2024

  Filename:	log_messages.c



  Description: implementation of log messages 

*/

#include "log_messages.h"

const char* formatGeneratingProcess = "%s: Generating process with PID %d and putting it into queue %d at time  %u:%09u\n";
const char* formatSendingMessage = "%s: Sending message to process with PID %d at time %u:%09u\n";
const char* formatReceivingMessage = "%s: Receiving that process with PID %d ran for %u nanoseconds\n";
const char* formatMovingProcess = "%s: Putting process with PID %d into queue %d\n";
const char* formatUnblockProcess = "%s: Unblocking Process PID %d at time %u:%09u\n";
const char* formatDispatchProcess = "%s: Dispatching process with PID %d from queue %d at time %u:%09u\n";
const char* formatDispatchTime = "%s: total time this dispatch was %d nanoseconds\n";
const char* formatTimeSliceNotUsed = "%s: not using its entire time quantum\n";
const char* formatPlacedInBlockedQueue = "%s: Putting process with PID %d into blocked queue\n";
const char* formatProcessTermination = "%s: Process with PID %d has decided to terminate.\n";
const char* formatTime = "%s: PID: %d SysClockS: %u SysClockNano: %09u\n";

// print no more than 10k lines to a file
int lfprintf(FILE *stream,const char *format, ... ) {
    static int lineCount = 0;
    lineCount++;

    if (lineCount > 10000){
      return 0;
    }

    va_list args;
    va_start(args, format);
    vfprintf(stream,format, args);
    va_end(args);

    return 1;
}

int log_moving_process_message(FILE *fd, int pid, int level, char *name) {
  int printToFile = 0;
  fprintf(stdout, formatMovingProcess, name, pid, level);
  printToFile = lfprintf(fd, formatMovingProcess, name, pid, level);
  return printToFile;
}

int log_unblocking_process_message(FILE *fd, int pid, SysClock p_time, char *name)
{
  int printToFile = 0;
  fprintf(stdout, formatUnblockProcess, name, pid, p_time.sec, p_time.nano);
  printToFile = lfprintf(fd, formatUnblockProcess, name, pid, p_time.sec, p_time.nano);
  return printToFile;
}

int log_blocked_process_message(FILE *fd, int pid, char* name)
{
  int printToFile = 0;
  fprintf(stdout, formatPlacedInBlockedQueue, name, pid);
  printToFile = lfprintf(fd, formatPlacedInBlockedQueue, name, pid);
  return printToFile;
}

int log_partial_time_slice_used_message(FILE *fd, char* name)
{
  int printToFile = 0;
  fprintf(stdout, formatTimeSliceNotUsed, name);
  printToFile = lfprintf(fd, formatTimeSliceNotUsed, name);
  return printToFile;
}

int log_send_message(FILE *fd, int pid, SysClock p_time, char *name)
{
  int printToFile = 0;
  fprintf(stdout, formatSendingMessage, name, pid, p_time.sec, p_time.nano);
  printToFile = lfprintf(fd, formatSendingMessage, name, pid, p_time.sec, p_time.nano);
  return printToFile;
}

int log_receive_message(FILE *fd, int pid, unsigned nano, char *name)
{
  int printToFile = 0;
  fprintf(stdout, formatReceivingMessage, name, pid, nano);
  printToFile = lfprintf(fd, formatReceivingMessage, name, pid, nano);
  return printToFile;
}

int log_termination_message(FILE *fd, int pid, char *name)
{
  int printToFile = 0;
  fprintf(stdout, formatProcessTermination, name, pid);
  printToFile = lfprintf(fd, formatProcessTermination, name, pid);  
  return printToFile;
}

int log_dispatched_process_message(FILE *fd, int pid, int queue, SysClock time, char *name)
{
  int printToFile = 0;
  fprintf(stdout, formatDispatchProcess, name, pid, queue, time.sec, time.nano);
  printToFile = lfprintf(fd, formatDispatchProcess, name, pid, queue, time.sec, time.nano);  
  return printToFile;
}

int log_dispatch_time_message(FILE *fd, int nano, char *name){
  int printToFile = 0;
  fprintf(stdout, formatDispatchTime, name, nano);\
  printToFile = lfprintf(fd, formatDispatchTime, name, nano);  
  return printToFile;
}

int log_process_generation_message(FILE *fd, int pid, int queue, SysClock time, char *name)
{
  int printToFile = 0;
  fprintf(stdout, formatGeneratingProcess, name, pid, queue, time.sec, time.nano);
  printToFile = lfprintf(fd, formatGeneratingProcess, name, pid, queue, time.sec, time.nano);
  return printToFile;
}

int print_status(FILE *fd, SysClock time, char *name)
{
  int pid = getpid();
  int printToFile = 0;
  fprintf(stdout, formatTime, name, pid, time.sec, time.nano);
  printToFile = lfprintf(fd, formatTime, name, pid, time.sec, time.nano);
  return printToFile;
}

int print_status_update_on_time(FILE *fd, PCB processTable[], SysClock time, char *name, int p_table_size)
{
  static SysClock statusClock = {0};
  static int prev_nano = -1;
  int statusPrinted = 0;
  // print status every half second
  if ((prev_nano > time.nano) || ((HALF_BILL > prev_nano) && (time.nano >= HALF_BILL)))
  { 
    print_status(fd, time, name);
    print_process_table(fd, processTable, p_table_size);
    increment_time(&statusClock, HALF_BILL, 0);
    statusPrinted = 1;
  }
  prev_nano = time.nano;
  
  return statusPrinted;
}

int print_process_table(FILE *fd, PCB table[], int tableSize)
{
  int printToFile = 0;
  printToFile = lfprintf(fd, "Process Table:\n");
  printToFile = lfprintf(fd, "| Entry | Occupied |    PID   |  StartS |    StartN    | Blocked | BlockedUntilS  |    BlockedUntilN  |\n");
  fprintf(stdout, "Process Table:\n");
  fprintf(stdout, "| Entry | Occupied |    PID   |  StartS |    StartN    | Blocked | BlockedUntilS | BlockedUntilN  |\n");
  char* format = "|%4d   |%5d     |%8d  |%5u    |   %09d  |%5d    |     %5u     |   %09d    |\n"; 
  for (int i = 0; i < tableSize; i++)
  {
    int occupied = table[i].occupied;
    int pid = table[i].pid;
    unsigned startSec = table[i].startSeconds;
    unsigned startNano = table[i].startNano;
    int blocked = table[i].blocked;
    unsigned blUnS = table[i].eventBlockedUntilSec;
    unsigned blUnN = table[i].eventBlockedUntilNano;

    printToFile = lfprintf(fd, format, i , occupied, pid, startSec, startNano, blocked, blUnS, blUnN);
    fprintf(stdout, format, i , occupied, pid, startSec, startNano, blocked, blUnS, blUnN);
  }
  return printToFile;
}
