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

int main(int argc, char *const argv[])
{
  // set random seed to clock time
  srand((unsigned)time(NULL));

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
  
  // create process table and mark all entries unoccupied
  int processIndex = 0;
  PCB processTable[p_table_size];
  // I think that this can be zeroed out with memset 
  for (int i = 0; i < p_table_size; i++){
    processTable[i].occupied = 0;
    processTable[i].pid = 0;
    processTable[i].startSeconds = 0;
    processTable[i].startNano = 0;
  }
  
  // control flags
  unsigned childrenToLaunch = parameters.proc;
  long unsigned nextLaunch = 0;
  int currentSimul = 0;

  // exec arg array and parameter buffers  
  char *args[3];
  char seconds[50] = "0"; 
  char nano[50] = "0";

  // print initial status and proccess table
  print_status(mainClock, argv[0]);
  print_pcb(processTable, p_table_size);
 
  // main loop
  while (RUN)  {

    /* increment clock nanoseconds
      TODO: increment clock turn into function
        clock function should take a max incremnent and number of prrocesses
        increment should be (max Increment / num processes)
    */
    mainClock->nano = ((mainClock->nano += INC_CLOCK) % SECOND_AP);
    // check if nanoseconds "rolled over" 
    if (0 == mainClock->nano) {
      // increment seconds
      mainClock->sec += 1;
    }
    
    // TODO: calculate next child
    // TODO: log sending message
    // TODO: send message to child
    // TODO: recievce message to child
    // TODO: log recieving message
    // TODO: if terminating
    // TODO: wait for termination
    // TODO: update Process table

    // print status every half second 
    if (0 == (mainClock->nano % HALF_SEC_AP)) {      
      print_status(mainClock, argv[0]);
      print_pcb(processTable, p_table_size);
    }
    // check if child ended
    pid_t endPID = waitpid(-1, NULL, WNOHANG);
    // 
    if (0 < endPID) {
      //printf("%d ended\n", endPID); 
      int PTableIndex = findProcessIndex(endPID, processTable, p_table_size);
      if (-1 == PTableIndex) {
        printf("cant find pid: %d in table exiting \n", endPID);
        break;
      } else {
        processTable[PTableIndex].occupied = 0;
        currentSimul -= 1;
      }   
    }
    // check if all children ended
    if (-1 == endPID && 0 == childrenToLaunch) {
      // all children completed exit loop
      break;
    }

    // fork new process if possible
    if (nextLaunch <= mainClock->nano){
      if(childrenToLaunch && (currentSimul < parameters.simul)) {
        sprintf(seconds, "%u", (int)getRandom(1, parameters.limit));
        sprintf(nano, "%lu", getRandom(0,BILLION));
        args[0] = "./user";
        args[1] = seconds;
        args[2] = nano;
        pid_t pid = fork();
        if (0 == pid) {
          execlp(args[0], args[0], args[1], args[2], NULL);
        } else {
          childrenToLaunch -= 1;
          currentSimul += 1;
          nextLaunch = (mainClock->nano + (parameters.launchInt * MILLION)) % BILLION;
          processTable[processIndex].occupied = 1;
          processTable[processIndex].pid = pid;
          processTable[processIndex].startSeconds = mainClock->sec;
          processTable[processIndex].startNano = mainClock->nano;
          // check process table for next unoccupied
          processIndex = getEmptyProcess(processIndex, processTable, p_table_size);
          if (-1 == processIndex) {
            fprintf(stderr, "%s\n", "process table is full exiting...");
            break;
          }
        }
      }
    }
  }

  if (0 == RUN) {
    // sighandler ended loop send SIGTERM to children
    for(int i = 0; i < p_table_size; i++) {
      if (1 == processTable[i].occupied) {
        kill(processTable[i].pid, SIGTERM);
        waitpid(processTable[i].pid, NULL, 0);
        processTable[i].occupied = 0;
      }
    }
  }
  print_status(mainClock, argv[0]);
  print_pcb(processTable, p_table_size);
  
  shmdt(mainClock);
  shmctl(shmid, IPC_RMID, NULL);
  
  return 0;
}

// signal handler handler
static void myhandler(int s) {
    // handler will end loop
		int errsave;
		errsave = errno;
		RUN = 0;
		errno = errsave;
}

// catch interrupts
static int setupinterrupt(void) { /* set up myhandler for SIGPROF */
		struct sigaction act;
		act.sa_handler = myhandler;
		act.sa_flags = 0;
		return (sigemptyset(&act.sa_mask) || sigaction(SIGINT, &act, NULL) || sigaction(SIGPROF, &act, NULL));
}

// set up time for program run time
static int setupitimer(void) { /* set ITIMER_PROF for 2-second intervals */
		struct itimerval value;
		value.it_interval.tv_sec = RunT;
		value.it_interval.tv_usec = 0;
		value.it_value = value.it_interval;
		return (setitimer(ITIMER_PROF, &value, NULL));
}


void print_usage(const char* name) {
  fprintf(stderr, "usage: %s [-h] [-n proc] [-s simul] [-t timeLimitForChildren] [-i intervalInMsToLaunchChildren] [-f logfile]\n",  name);
  fprintf(stderr, "\th -- help: prints help and usage information\n");
  fprintf(stderr, "\tn -- proc: the total number of processes to spawn valid values are 1 - 40.\n");
  fprintf(stderr, "\ts -- simul: the number of processes to run simultaneously valid values 1 - 10.\n");
  fprintf(stderr, "\tt -- timeLimitForChildren: t + random nanoseconds is the maximum time a child process will run. Valid values are 1 - 59.\n");
  fprintf(stderr, "\ti -- intervalInMsToLaunchChildren: the minimum amount of time in milliseconds between child processes being launched. Valid values are 0 - 1000\n\n");
  fprintf(stderr, "\tf -- lof file: the path to log file where %s output is written in addition to stdout\n", name);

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
    case 'f':
      params->logfile = optarg;
      // TODO: error checking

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

void print_pcb(PCB *table, int tableSize){
  printf("Process Table:\n");
  printf("Entry Occupied PID  StartS  StartN\n");
  for (int i = 0; i < tableSize; i++) {
    printf("%d \t", i); 
    printf("%d \t", table[i].occupied);
    printf("%d \t", table[i].pid);
    printf("%u \t", table[i].startSeconds);
    printf("%d \n", table[i].startNano);
  }
}

void print_status(SysClock * clock, char *name) {
  printf("%s PID: %d SysClockS: %u SysClockNano: %llu\n", name, getpid(), clock->sec, clock->nano);
}
 
long unsigned getRandom(int min, long unsigned max) {
  // returns a random number between min and max 
  long unsigned randValue = rand();
  return ((randValue % max) + min);
}

int getEmptyProcess(int currentIndex, PCB *processTable, int tableSize) {
  int open = -1; 
  for (int i = currentIndex + 1; i != currentIndex; i = (i+1)%tableSize) {
    if (processTable[i].occupied == 0) {
      open = i;
      break;
    }
  }
  return open;
}

int findProcessIndex(int pid, PCB *processTable, int tableSize) {
  int found = -1;
  for (int i = 0; i < tableSize; i++) {
    if (pid == processTable[i].pid) {
      found = i;
      break;
    }
  } 
  return found;
}

int log_send_message(FILE* fd, int id, int pid, SysClock p_time, char *name){
  int char_written =  fprintf(fd, "%s: Sending message to worker %d PID %d at time %u:%lu\n", name, id, pid, p_time.sec, p_time.nano);
  return char_written;
}

int log_recieve_message(FILE* fd, int id, int pid, SysClock p_time, char *name){
  int char_written =  fprintf(fd, "%s: Recieving message from worker %d PID %d at time %u:%lu\n", name, id, pid, p_time.sec, p_time.nano);
  return char_written;
}

int log_termination(FILE* fd, int id, int pid, char *name){
  int char_written =  fprintf(fd, "%s: Worker %d PID %d planning to terminate.\n", name, id, pid);
  return char_written;
}