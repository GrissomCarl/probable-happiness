/*******************************************************************************
*	Author: Carl Grissom
*	Date: 01/25/2024
* Filename: oss.c
*
*	Description: 
* CMP_SCI 4760 project 1. 
* oss uses getopt to accept parameters for the number of processes to run, the 
* number of simultanious proccesses running and the number of iterations the 
* user process called will run.
*  
* ./oss [-h] [-n proc] [-s simul] [-t iter]
*
*******************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#define DEBUG 1

void print_usage(const char * name) {

  printf("%s usage\n", name);

}

int main(int argc, char *argv[])
{

  char opt;
  int proc = 0, simul = 0, iter = 0;
  while (-1 != (opt = getopt(argc, argv, "ht:n:c:")))
  {
    switch (opt)
    {
    case 'h':
      // print usage
      print_usage(argv[0]);
      return 0;
      break;

    case 't':
      // assign value to proc
      sscanf(optarg, "%d", &proc);
      // error checking needed
      break;

    case 'n':
      // assign value to simul
      sscanf(optarg, "%d", &simul);
      // error checking needed
      break;

    case 'c':
      // assign value to iter
      sscanf(optarg, "%d", &iter);
      // error checking needed
      break;

    case ':':
      // no required argument provided
      printf("Required parameter not supplied \n");
      print_usage(argv[0]);
      return -1;
      break;

    case '?':
      // invalid option entered
      printf("Invalid option supplied\n");
      print_usage(argv[0]);
      return -1;
      break;
    default:
      // error what happened
      printf("error unknown case\n");
      return -1;
    }
  }

#ifdef DEBUG
  printf("proc:%d\nsimul:%d\niter:%d\n", proc, simul, iter);
#endif


  /* code */
  return 0;
}


// fork simul processes

// wait for processes to end
// I am not sure about using exec how will I know when it is done?



// as processes end 
// fork new process 
// upto simul 
// untill proc 