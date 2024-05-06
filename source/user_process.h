/*
  Author:	Carl Grissom
  Date:	04/20/2024
  Filename:	user_process.h

  Description:

*/

#ifndef USER_PROCESS_H
#define USER_PROCESS_H

#include <errno.h>
#include <limits.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <sys/shm.h>
#include <sys/time.h>
#include <unistd.h>

#include "my_timer.h"
#include "user_process.h"
#include "resources.h"

#define _ClockKEY_ 867530


typedef struct {
  long mtype;
  int pid;
  int rtype;
  int message;
} Msg_Buffer;

static int msqid;
static int clockShmID;
My_Timer *systemClock;
FILE* logFile;

static int getRequest();
static int going_to_terminate();
static int requests_before_term_check();
static int getPage();
static int getOffset();
static int determineReadWrite();
static int getRandom(int, int);

/* Signal Functions*/
static void my_handler(int s);
static int set_up_interrupt(void);

/* IPC Functions */
static key_t get_message_queue_key(char *file_path);
static int attach_message_queue(key_t key);
static int send_message(Msg_Buffer *buffer);
static int attach_shm();
static int request_random_resource(Allocation_Table, Allocation_Table);
static int release_random_resource(Allocation_Table);

/* Logging Functions */
static void logRequest(FILE*, int, int, My_Timer);
static void logResponse(FILE*, int, My_Timer);
static void logRequestStats(FILE*, int, int);
static void writeLogRequest(int, int, My_Timer);
static void writeLogResponse(int, My_Timer);
static void writeLogRequestStats(int, int);





/* Testing Functions */
void test();
#endif