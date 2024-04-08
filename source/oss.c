/*
  Author:	Carl Grissom
  Date:	04/03/2024
  Filename:	oss.c

  Description: simple operating system launches processes, communicates with
  running child processes, distributing requested resources, and checking for
  and eliminating deadlocks. See README for additional information.

*/

#include "oss.h"



int main(int argc, char *argv[])
{
  /* code */
  programName = argv[0];


  if (-1 == get_options(argc, argv)){
  } else {
    printf("%d\n%d\n%d\n%s\n", numberOfProcesses, numberOfSimultaneousProcesses, launchInterval, logFile);
  }
  return 0;
}

void print_usage()
{
  fprintf(stderr, "%s %s ", "usage:", programName);
  fprintf(stderr, "%s\n", "[-h] [-n proc] [-s simul] [-i intervalInMsToLaunchChildren] [-f logfile]");
  fprintf(stderr, "\t%s\n", "h -- help: prints help and usage information");
  fprintf(stderr, "\t%s\n", "n -- proc: the total number of processes to spawn valid values are 1 - 100.");
  fprintf(stderr, "\t%s\n", "s -- simul: the number of processes to run simultaneously valid values 1 - 10.");
  fprintf(stderr, "\t%s\n", "i -- intervalInMsToLaunchChildren: the minimum amount of time in milliseconds between child processes being launched. Valid values are 0 - 1000");
  fprintf(stderr, "\t%s %s %s\n", "f -- logfile: the path to log file where", programName, "output is written in addition to stdout");
  fprintf(stderr, "\t\t%s\n\n", "log file has a path limit of 100 chars.");
  fprintf(stderr, "%s %s ", programName, "has a runtime limit of 60 real world seconds. Clock time reported by");
  fprintf(stderr, "%s %s\n\n", programName, "is an estimated and not accurate with a real world clock.\n");
}

int assign_parameter(char *s, int *set)
{
  return sscanf(s, "%u", set);
}

int get_options(int argc, char *argv[])
{
  if (2 > argc)
  {
    print_usage(programName);
    return -1;
  }

  int procSet = 1;
  int simulSet = 1;
  int intervalSet = 1;
  int logFileSet = 1;
  int logFPLength = 0;
  char opt;

  while (-1 != (opt = getopt(argc, argv, cmd_options)))
  {
    switch (opt)
    {
    case 'h':
      break;
    case 'n':
      // create and check for limit of number of processes
      // assign value to proc
      procSet = assign_parameter(optarg, &numberOfProcesses);
      // error check
      if ((0 >= procSet) || (0 > numberOfProcesses) || (100 < numberOfProcesses))
      {
        // fprintf(stderr, "-n proc - invalid parameter: %s\n", optarg);
        procSet = 0;
      }
      break;

    case 's':
      // assign value to simul
      simulSet = assign_parameter(optarg, &numberOfSimultaneousProcesses);
      // error check
      if ((0 >= simulSet) || (0 > numberOfSimultaneousProcesses) || (18 < numberOfSimultaneousProcesses))
      {
        // fprintf(stderr, "-s simul - invalid parameter: %s\n", optarg);
        simulSet = 0;
      }
      break;

    case 'i':
      // assign value to limit
      intervalSet = assign_parameter(optarg, &launchInterval);
      // error check
      if ((0 >= intervalSet) ||
          (0 > launchInterval) ||
          (100000 < launchInterval))
      {
        //fprintf(stderr, "-i intervalInMsToLaunchChildren - \
                        invalid parameter: %s\n",optarg);
        intervalSet = 0;
      }
      break;
    case 'f':
      logFPLength = sscanf(optarg, "%s", logFile);
      if (0 >= logFPLength)
      {
        // printf("failed to set log file path: %s\n", optarg);
        logFileSet = 0;
      }
      break;

    case '?':
      // invalid option entered
      printf("Invalid option supplied: %c\n", optopt);
      break;
    default:
      break;
    }
  }

  int success;
  if (intervalSet && simulSet && procSet && logFPLength)
  {
    success = 0;
  }
  else
  {
    success = -1;
    print_usage(argv[0]);
  }
  return success;
}

// signal handler handler
static void my_handler(int s)
{
  // handler will end loop
  int errsave;
  errsave = errno;
  interrupted = 1;
  errno = errsave;
}

// catch interrupts
static int setup_interrupt(void)
{ /* set up myhandler for SIGPROF */
  struct sigaction act;
  act.sa_handler = my_handler;
  act.sa_flags = 0;
  return (sigemptyset(&act.sa_mask) || sigaction(SIGINT, &act, NULL) || sigaction(SIGPROF, &act, NULL));
}

// set up time for program run time
static int setup_itimer(void)
{ /* set ITIMER_PROF */
  struct itimerval value;
  value.it_interval.tv_sec = ossRunTime;
  value.it_interval.tv_usec = 0;
  value.it_value = value.it_interval;
  return (setitimer(ITIMER_PROF, &value, NULL));
}