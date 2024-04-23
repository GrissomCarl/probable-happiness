/*
  Author:	Carl Grissom
  Date:	04/20/2024
  Filename:	user_process.h

  Description:

*/

#ifndef USER_PROCESS_H
#define USER_PROCESS_H

#include <stdio.h>
#include <stdlib.h>
#include <sys/time.h>
#include <unistd.h>

typedef struct {
  long mtype;
  int message;
} Msg_Buffer;

int getRequest();
int going_to_terminate();
int requests_before_term_check();
static int getPage();
static int getOffset();
static int determineReadWrite();
static int getRandom(int, int);

void test();

#endif