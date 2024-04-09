/*
  Author:	Carl Grissom
  Date:	03/13/2024
  Filename:	process_table.c

  Description:

*/

#include "process_table.h"

void initialize_process_table(PCB *processTable, int p_table_size)
{
  for (int i = 0; i < p_table_size; i++)
  {
    processTable[i].pid = 0;
    processTable[i].occupied = 0;
    processTable[i].blocked = 0;
    processTable[i].startSeconds = 0;
    processTable[i].startNano = 0;
    processTable[i].eventBlockedUntilSec = 0;
    processTable[i].eventBlockedUntilNano = 0;
  }
}

void add_process_to_table(PCB *processTable, int index, pid_t pid, unsigned sec, unsigned nano) {
  processTable[index].occupied = 1;
  processTable[index].pid = pid;
  processTable[index].startSeconds = sec;
  processTable[index].startNano = nano;
}

void remove_process_from_table(PCB *processTable, int index) {
  processTable[index].occupied = 0;
}

void block_process_in_table(PCB *processTable, int index, pid_t pid, unsigned sec, unsigned nano) {
  processTable[index].blocked = 1;
  processTable[index].eventBlockedUntilSec = sec;
  processTable[index].eventBlockedUntilNano = nano;
}

int print_process(PCB process) {
  int occupied = process.occupied;     
  int pid = process.pid;        
  int strtSec = process.startSeconds; 
  int strtNano = process.startNano;    
  int blocked = process.blocked;      
  int bUnSec = process.eventBlockedUntilSec;   
  int bUnNano = process.eventBlockedUntilNano;  
  char *format = "pid: %d occupied: %d start time: %u:%09u blocked: %d blocked until: %u:%09u\n";
  printf(format, pid, occupied, strtSec, strtNano, blocked, bUnSec, bUnNano);
  return 1;
}

int print_pcb(FILE *fd, PCB table[], int tableSize)
{
  for (int i = 0; i < tableSize; i++){
    print_process(table[i]);
  }
  return 0;
}

int get_empty_process(PCB *processTable, int currentIndex, int tableSize)
{
  int open = -1;
  for (int x = 0; x <= tableSize; x++)
  {
    int i = (x + currentIndex) % tableSize;
    if (processTable[i].occupied == 0)
    {
      open = i;
      break;
    }
  }
  return open;
}

int get_next_running_process(PCB *processTable, int currentIndex, int tableSize)
{
  int runable = -1;
  for (int x = 1; x <= tableSize + 1; x++)
  {
    int i = (x + currentIndex) % tableSize;
    if (processTable[i].occupied == 1 && processTable[i].blocked == 0)
    {
      runable = i;
      break;
    }
  }
  return runable;
}

int find_process_index(PCB *processTable, int pid, int tableSize)
{
  int found = -1;
  for (int i = 0; i < tableSize; i++)
  {
    if (pid == processTable[i].pid)
    {
      found = i;
      break;
    }
  }
  return found;
}
