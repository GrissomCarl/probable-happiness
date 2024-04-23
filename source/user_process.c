/*
  Author:	Carl Grissom
  Date:	04/20/2024
  Filename:	user_process.c

  Description:

*/

#include "user_process.h"


int getRequest()
{

  int page = getPage();
  int offset = getOffset();
  int type = determineReadWrite();
  int request = type * ((page * 1023) + offset);

  return request;
}

int going_to_terminate()
{
  int termination = getRandom(0, 2);
  return termination;
}

int requests_before_term_check()
{
  int numRequests = getRandom(900, 1101);
  return numRequests;
}

int getPage()
{
  int page = getRandom(0, 64);
  return page;
}

int getOffset()
{
  int offset = getRandom(0, 1024);
  return offset;
}

int determineReadWrite()
{
  int type = 0;
  int temp = getRandom(0, 6);
  if (temp > 1)
  {
    type = 1;
  }
  else
  {
    type = -1;
  }
  return type;
}

int getRandom(int min, int max)
{
  // returns a random number between min and max
  int randValue = rand();
  return ((randValue % max) + min);
}

void test()
{
  int pages[64] = {0};
  int offset[1024] = {0};
  int reads = 0;
  int writes = 0;

  for (int i = 0; i < 63000; i++)
  {
    int temp = getPage();
    pages[temp] += 1;
  }

  for (int i = 0; i < 1023000; i++)
  {
    int temp = getOffset();
    offset[temp] += 1;
  }

  for (int i = 0; i < 1000; i++)
  {
    int temp = determineReadWrite();
    if (1 == temp)
    {
      reads += 1;
    }
    else
    {
      writes += 1;
    }
  }

  printf("reads: %d\nwrites: %d\n", reads, writes);

  int pagesSum = pages[0];
  int pagesMin = pages[0];
  int pagesMax = pages[0];

  for (int i = 1; i < 64; i++)
  {
    if (pagesMin > pages[i])
    {
      pagesMin = pages[i];
    }
    if (pagesMax < pages[i])
    {
      pagesMax = pages[i];
    }
    pagesSum += pages[i];
  }
  int pageAvg = pagesSum / 64;
  printf("pages min: %d\npagesMax: %d\npagesAvg: %d\n", pagesMin, pagesMax, pageAvg);

  int offsetSum = 0;
  int offsetMin = offset[0];
  int offsetMax = offset[0];

  for (int i = 1; i < 1024; i++)
  {
    if (offsetMin > offset[i])
    {
      offsetMin = offset[i];
    }
    if (offsetMax < offset[i])
    {
      offsetMax = offset[i];
    }
    offsetSum += offset[i];
  }
  int offsetAvg = offsetSum / 1023;
  printf("offset min: %d\noffset Max: %d\noffset Avg: %d\n", offsetMin, offsetMax, offsetAvg);

}
