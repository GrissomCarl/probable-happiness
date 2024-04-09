/*
  Author:	Carl Grissom
  Date:	03/13/2024
  Filename:	process_table.h

  Description:

*/

#ifndef PROCESS_TABLE_H
#define PROCESS_TABLE_H

#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <unistd.h>

typedef struct {
  int occupied;     // true or false
  pid_t pid;        // process id of this child
  int startSeconds; // time when forked
  int startNano;    // time when forked
  int blocked;      // is process blocked
  int eventBlockedUntilSec;   // sec process will unblock
  int eventBlockedUntilNano;  // nano sec process wil unblock
} PCB;

void initialize_process_table(PCB *processTable, int p_table_size);
void add_process_to_table(PCB *processTable, int index, pid_t pid, unsigned sec, unsigned nano);
void remove_process_from_table(PCB *processTable, int index);
void block_process_in_table(PCB *processTable, int index, pid_t pid, unsigned sec, unsigned nano);
int print_pcb(FILE *fd, PCB table[], int tableSize);
int get_empty_process(PCB *processTable, int currentIndex, int tableSize);
int get_next_running_process(PCB *processTable, int currentIndex, int tableSize);
int find_process_index(PCB *processTable, int pid, int tableSize);
int print_process(PCB process);

#endif