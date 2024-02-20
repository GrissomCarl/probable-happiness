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

#include "oss.h"
#include "support.h"

int RUN = 1; // loop control flag
const int RunT = 20; // timer interval

// SIG handler
static void myhandler(int s) {
    // handler will end loop
		int errsave;
		errsave = errno;
		RUN = 0;
		errno = errsave;
}
// TODO signal handler for SIGINT

// TODO signal handler for timing
static int setupinterrupt(void) { /* set up myhandler for SIGPROF */
		struct sigaction act;
		act.sa_handler = myhandler;
		act.sa_flags = 0;
		return (sigemptyset(&act.sa_mask) || sigaction(SIGPROF, &act, NULL));
}
static int setupitimer(void) { /* set ITIMER_PROF for 2-second intervals */
		struct itimerval value;
		value.it_interval.tv_sec = RunT;
		value.it_interval.tv_usec = 0;
		value.it_value = value.it_interval;
		return (setitimer(ITIMER_PROF, &value, NULL));
}

int main(int argc, char *const argv[])
{
  // set up interrupt signals 
  if (-1 == setupinterrupt()) {
    perror("Failed to setup handler for SIGPROF");
    return EXIT_FAILURE;
  }
  // setup interval timer
  if (-1 == setupitimer()) {
    perror("Failed to setup the ITIMER_PROF interval timer.");
    return EXIT_FAILURE;
  }
  // get command options
  Run_Options parameters; 
  if (EXIT_FAILURE == getoptions(argc, argv, cmd_options, &parameters)){
    return EXIT_FAILURE;
  }

  // create shared memory
  int shmid = shmget(SHMKEY, sizeof(SysClock), 0777 | IPC_CREAT);
  if (-1 == shmid) {
    fprintf(stderr, "shmget failure");
    return EXIT_FAILURE;
  }  

  // attach shared memory 
  SysClock * mainClock = (SysClock *) (shmat(shmid, 0, 0));
  
  // initialize clock
  mainClock->sec = 0;
  mainClock->nano = 0;

  pid_t pid = fork();

  if (0 != pid) {
    // parent run clock function 
    while (RUN) {
      // FIXME replace with increment_clock 
      mainClock->nano = ((mainClock->nano += 1) % SECOND_AP);
      if (0 == mainClock->nano) {
        mainClock->sec += 1;
      }
      if (((3 * mainClock->nano) == HALF_SEC_AP) || 0 == mainClock->nano) {
        printf("clock   s:%u n:%llu\n", mainClock->sec, mainClock->nano);
      }

    }  
  } else { 

      char *args[3] = {"./user", "5", "100000"};
      execlp(args[0], args[0], args[1], args[2], NULL);
  }
  
  
  while(wait(NULL)>0){;};
  
  printf("SysClock: %u:%f\n", mainClock->sec, ((float)(3 * mainClock->nano) /(float)BILLION) );

  shmdt(mainClock);
  shmctl(shmid, IPC_RMID, NULL);
  
  return 0;
}

void print_usage(const char* name) {
  fprintf(stderr, "usage: %s [-h] [-n proc] [-s simul] [-t timeLimitForChildren] [-i intervalInMsToLaunchChildren]\n",  name);
  fprintf(stderr, "\th -- help: prints help and usage information\n");
  fprintf(stderr, "\tn -- proc: the total number of processes to spawn valid values are 1 - 40.\n");
  fprintf(stderr, "\ts -- simul: the number of processes to run simultaneously valid values 1 - 10.\n");
  fprintf(stderr, "\tt -- timeLimitForChildren: t + random nanoseconds is the maximum time a child process will run. Valid values are 1 - 59.\n");
  fprintf(stderr, "\ti -- intervalInMsToLaunchChildren: the minimum amount of time in milliseconds between child processes being launched. Valid values are 0 - 1000\n\n");

  fprintf(stderr, "%s has a runtime limit of 60 real world seconds. Clock time reported by %s is an estimated as the clock is estimated and not accurate with a real world clock.\n\n", name, name);
}

int assign_parameter(char* s, int *set){
  return sscanf(s, "%d", set); 
}

int getoptions(int argc, char *const argv[], char * cmd_options, Run_Options * params) {
  if (2 > argc) {
    print_usage(argv[0]);
    return EXIT_FAILURE;
  }
  char opt;
  int proc_set = 0;
  int simul_set = 0;
  int limit_set = 0;
  int iterval_set = 0;
  while (-1 != (opt = getopt(argc, argv, cmd_options))) {
    switch (opt)
    {
    case 'h':
      // print usage
      print_usage(argv[0]);
      return EXIT_FAILURE;
      break;
    case 'n':
      // create and check for limit of number of processes
      // assign value to proc
      proc_set = assign_parameter(optarg, &params->proc);
      // error check
      if ((0 == proc_set) || (0 > params->proc) || (40 < params->proc)) {
        fprintf(stderr, "-n proc - invalid parameter: %s\n", optarg);
        print_usage(argv[0]);
        return EXIT_FAILURE;
      }
      break;

    case 's':
      // assign value to simul  
      simul_set = assign_parameter(optarg, &params->simul);
      // error check
      if ((0 == simul_set) || (0 > params->simul) || (10 < params->simul)) {
        fprintf(stderr, "-s simul - invalid parameter: %s\n", optarg);
        print_usage(argv[0]);
        return EXIT_FAILURE;
      }
      break;

    case 't':
      // assign value to iter
      limit_set = assign_parameter(optarg, &params->limit);
      // error check
      if ((0 == limit_set) || (0 > params->limit) || (59 < params->limit)) {
        fprintf(stderr, "-t timeLimitForChildren - invalid parameter: %s\n", optarg);
        print_usage(argv[0]);
        return EXIT_FAILURE;
      }
      break;
    
    case 'i':
      // assign value to limit
      iterval_set = assign_parameter(optarg, &params->launchInt);
      // error check
      if ((0 == iterval_set) || \
          (0 > params->launchInt) || \
          (100000 < params->simul)) {
        fprintf(stderr, "-i intervalInMsToLaunchChildren - \
                        invalid parameter: %s\n", optarg);
        print_usage(argv[0]);
        return EXIT_FAILURE;
      }
      break;
    
    case '?':
      // invalid option entered
      printf("Invalid option supplied: %c\n", optopt);
    default:
      print_usage(argv[0]);
      return EXIT_FAILURE;  
    }
  }
  if (iterval_set && simul_set && limit_set && proc_set) {
    return EXIT_SUCCESS;
  }
  return EXIT_FAILURE;
}

void increment_clock(SysClock * clock) {
  // clock code from initial need to think about how this should work 
  printf("run: %d\n", RUN);
  printf("pid: %d\tppid: %d\n", getpid(), getppid());
  unsigned long long i = 0;
  while (1) {
    i += 1;
    clock->nano = (clock->nano + 1) % 250000000;
    if (0 == clock->nano) {
      clock->sec += 1;
    }
    //if (0 == clock->nano % 2500000) {
     //printf("iter: %lld \nSysClock: %d:%ld\n", i, clock->sec, clock->nano);
    //}
    if (RUN == i) {
      break;
    }
  }
}

void print_pcb(){

}

void print_status() {
  printf("%s PID: %d SysClockS: %d SysClockNano: %ld\n", "test", getpid(), 0, 0l);
  printf("Process Table:\n");
  printf("Entry Occupied PID  StartS  StartN\n");
  for (int i = 0; i < p_table_size; i++) {
    print_pcb();
  }

}