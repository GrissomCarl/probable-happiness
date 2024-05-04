/*
  Author:	Carl Grissom
  Date:	04/20/2024
  Filename:	oss.h

  Description:

*/

#ifndef OSS_H
#define OSS_H

#include <errno.h>
#include <getopt.h>
#include <limits.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <sys/shm.h>
#include <sys/time.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include "my_timer.h"
#include "process_table.h"

#define _ClockKEY_ 867530
#define _RunTime_ 5;

typedef struct
{
  long mtype;
  int pid;
  int rtype;
  int message;
} Msg_Buffer;

enum terminated
{
  false,
  true
};

enum requestFlag
{
  p_write = -1,
  p_error = 0,
  p_read = 1
};

static int msqid;
static int clockShmID;
My_Timer *systemClock;

FILE *logFile;
char fileName[101];
int maxProcesses;
int maxSimultaneous;
int launchInterval;

/* Signal Functions */
static void my_handler(int s);
static int setup_interrupt(void);
static int setup_itimer(void);

/* IPC Functions */
static int create_shm();
static key_t get_message_queue_key(char *);
static int create_message_queue(key_t);
static int send_message(Msg_Buffer *);

/* OSS support functions */
int get_options(int argc, char *const argv[], char *cmd_options);
int assign_parameter(char *s, int *set);
void print_usage(const char *name);
PCB create_new_process(int, My_Timer);
int launch_new_process(int, int, My_Timer*);
void print_process_table(FILE *, ProcessTable);
void print_status_update(FILE*, ProcessTable, FrameTable, My_Timer*);
void print_status(FILE*, ProcessTable, FrameTable);

#endif