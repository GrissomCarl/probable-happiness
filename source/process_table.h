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

#include "memory.h"

typedef struct {
  int occupied;
  int id;
  int dirtyBit;
  int scBit;
} Page;

typedef struct {
  int size;
  int page[64];
} PageTable;

typedef struct
{
  int size;
  int nextFrame;
  Page page[256];
} FrameTable;

typedef struct {
  pid_t pid;        // process id of this child
  int occupied;     // true or false
  int blocked;
  int startSeconds; // time when forked
  int startNano;    // time when forked
  int blockedUntilSeconds;
  int BlockedUntilNanoseconds;
  PageTable page;
} PCB;

typedef struct {
  int size;
  PCB process[20];
} ProcessTable;

typedef struct {
  int index;
  int address;
  int request;
  int unblockSec;
  int unblockNano;
} BlockedProcess;

typedef struct {
  int size;
  int head;
  int tail;
  BlockedProcess list[20];
} BlockedQueue;

BlockedProcess generate_blocked_process(int, int, int, int, int);
void initialize_blocked_queue(BlockedQueue*);
void initialize_process_table(ProcessTable*);
void add_process_to_table(ProcessTable*, PCB);
void remove_process_from_table(ProcessTable*, int);
void block_process_in_table(ProcessTable*, pid_t);
int get_empty_process_index(ProcessTable);
int get_next_running_process_index(ProcessTable);
int find_process_index(ProcessTable, pid_t);

void initialize_page(Page*);
void initialize_page_table(PageTable*);
void initialize_frame_table(FrameTable*);
void initialize_process_page_table(PageTable* pt);

void print_process(FILE*, PCB);
void print_page(FILE*, Page);
void print_process_page_table(FILE* fd, int pid, PageTable pgt[]);
void print_frame_table(FILE*, FrameTable);

#endif