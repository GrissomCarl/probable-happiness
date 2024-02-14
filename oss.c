/*
  Author: Carl Grissom
  Date: 02/12/2024
  Filename: oss.c

  Description: CMP SCI 4760 project 2

  Creates and manages -s simultaneous executions of the user process until all 
  -n process have been completed. management process will start processes with
  time between 1 and -t, with no less than -i "nano seconds" between launching 
  a child process. 
  Every half "second" management process will output status including process 
  table.

  Program should terminate after 60 seconds and catch cntrl-c freeing shared 
  memory and terminating all children.

  Example Status: 

  OSS PID: xx SysClocks: X SysClockNano: xx
  Process Table:
  Entry Occupied PID StartS StartN
    x      x       x     x     x
    x      x       x     x     x
    x      x       x     x     x
    ...
*/
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

const int p_table_size = 20;

struct PCB {
  int occupied;     // true or false
  pid_t pid;        // process id of this child
  int startSeconds; // time when forked
  int startNano;    // time when forked
}; 

void print_pcb() {

}

void print_status() {
  printf("%s PID: %d SysClockS: %d SysClockNano: %ld\n", "test", getpid(), 0, 0);
  print("Process Table:\n");
  print("Entry Occupied PID  StartS  StartN\n");
  for (int i = 0; i < p_table_size; i++) {
    print_pcb();
  }

}



int main(int argc, char const *argv[])
{
  struct PCB processTable[p_table_size];

  /* code */
  return 0;
}
