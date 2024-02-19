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

volatile int RUN = 1;
const int RunT = 20;
// TODO signal handler for SIGINT
//   needs to kill all children and 
//   handle shmem 

// TODO signal handler for timing
//   needs to kill all children and 
//   handle shmem 
static void myhandler(int s) {
		int errsave;
		errsave = errno;
		RUN = 0;
		errno = errsave;
}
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




// TODO getopt

// TODO usage

// TODO print_status



int main(int argc, char const *argv[])
{
  struct PCB processTable[p_table_size];
  Run_Options parameters;
  // getopt
  if (EXIT_FAILURE == getoptions(argc, argv, cmd_options, &parameters)){
    return EXIT_FAILURE;
  }
  
  // parameters check 

  // create shared memory
  int shmid = shmget(SHMKEY, sizeof(SysClock), 0777 | IPC_CREAT);
  if (-1 == shmid) {
    fprintf(stderr, "shmget failure");
    return EXIT_FAILURE;
  }  

  // attach shm 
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

void print_usage(const char * name) {
  fprintf(stderr, "usage: %s [-h] [-n proc] [-s simul] \
                  [-t timeLimitForChildren] \
                  [-i intervalInMsToLaunchChildren\n",  name);
  fprintf(stderr, "\th -- help: prints help and usage information\n");
  fprintf(stderr, "\tn -- proc: the total number of processes to spawn valid \
                  values are 1 - 40.\n");
  fprintf(stderr, "\ts -- simul: the number of processes to run \
                  simultaniously valid values 1 - 10.\n");
  fprintf(stderr, "\tt -- timeLimitForChildren: t + random nanoseconds \
                  is the maximum time a child process will run. Valid values are 1 - 59.\n");
  fprintf(stderr, "-i -- intervalInMsToLaunchChildren: the minimum amount of time in milliseconds between child proccesses being launched. Valid values are 0 - 1000\n\n");
fprintf(stderr, "%s has a runtime limit of 60 real world seconds. Clock \
                  time reported by %s is an estimated as the clock is \
                  estimated and not accurate with a real world clock.\
                  \n\n", name);
}

int assign_parameter(char* s, int *set){
  return sscanf(s, "%d", set); 
}

int getoptions(int argc, char * argv, char * cmd_options, Run_Options * param) {
  int variable_set = 0;
  while (-1 != (opt = getopt(argc, argv, cmd_options)))
  {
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
      variable_set = assign_parameter(optarg, &param->proc);
      // error check
      if ((0 == variable_set) || (0 > param->proc) || (40 > param->proc)) {
        fprintf(stderr, "-n proc - invalid parameter: %s\n", optarg);
        print_usage(argv[0]);
        return EXIT_FAILURE;
      }
      variable_set = 0;
      break;

    case 's':
      // assign value to simul  
      variable_set = assign_parameter(optarg, &param->simul);
      // error check
      if ((0 == variable_set) || (0 > param->simul) || (10 > param->simul)) {
        fprintf(stderr, "-s simul - invalid parameter: %s\n", optarg);
        print_usage(argv[0]);
        return EXIT_FAILURE;
      }
      variable_set = 0;
      
      break;

    case 't':
      // assign value to iter
      variable_set = assign_parameter(optarg, &param->limit);
      
      // error check
      if ((0 == variable_set) || (0 > param->limit) || (59 > param->limit)) {
        fprintf(stderr, "-t timeLimitForChildren - invalid parameter: %s\n", optarg);
        print_usage(argv[0]);
        return EXIT_FAILURE;
      }
      variable_set = 0;
      break;
    case 'i':
      // assign value to limit
      variable_set = assign_parameter(optarg, &param->launchInt);
      // error check
      if ((0 == variable_set) || \
          (0 > param->launchInt) || \
          (1000 > param->simul)) {
        fprintf(stderr, "-i intervalInMsToLaunchChildren - \
                        invalid parameter: %s\n", optarg);
        print_usage(argv[0]);
        return EXIT_FAILURE;
      }
      variable_set = 0;
      break;
    case '?':
      // invalid option entered
      printf("Invalid option supplied: %c\n", optopt);
    default:
      print_usage(argv[0]);
      return EXIT_FAILURE;  
    }
  }
  return EXIT_SUCCESS;
}

void increment_clock(SysClock * clock) {
  // clock code from initial need to think about how this should work 
  printf("run: %lld\n", RUN);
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