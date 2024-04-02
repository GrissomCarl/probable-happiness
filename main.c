/*
  Author:	Carl Grissom
  Date:	03/16/2024
  Filename:	main.c

  Description: main driver for project 4 "oss".
  
*/

#include "main.h"

int main(int argc, char *const argv[])
{

  Run_Options parameters;

  FILE *fd;
 
  unsigned childrenToLaunch;
  SysClock launchClock = {0};
  int currentSimul = 0;
  int processesCompleted = 0;

  // exec arg array and parameter buffers
  char *user_args[3];
  user_args[0] = "./user";
  char seconds[50] = "0";
  char nano[50] = "0";

  SysClock spinTime = {0};
  SysClock waitTime = {0};
  SysClock dispatchTime = {0};
  SysClock processRunTime = {0};
  SysClock runTimeOfProcesses = {0};



  unsigned long long expectedProcessRunTimeNano = 0;
  unsigned long long actualProcessRunTimeNano = 0;

  int p_table_size = 20;
  int blockedTableSize = 20;
  int mlfqSize = 20;

  PCB *blockedQueue[blockedTableSize];
  int totalBlockedProcesses = 0;
  int blockedQueueHead = 0;
  int blockedQueueTail = 0;

  N_MLFQ mlfq;
  initialize_n_mlfq(&mlfq);

  // create
  char *msq_file = "msq_queue.txt";
  system("touch msq_queue.txt");

  // set random seed to clock time
  srand((unsigned)time(NULL));

  int spinTimeNano = SPIN_TIME;
  int newProcessTimeNano = GENERATION_TIME;
  int dispatchTimeNano = DISPATCH_TIME;
  int unblockTimeNano = UNBLOCK_TIME;

  // set up interrupt signals
  if (EXIT_FAILURE == setupinterrupt())
  {
    perror("Failed to setup handler for SIGPROF");
    return EXIT_FAILURE;
  }

  // setup interval timer
  if (EXIT_FAILURE == setupitimer())
  {
    perror("Failed to setup the ITIMER_PROF interval timer.");
    return EXIT_FAILURE;
  }

  // get command options
  if (EXIT_FAILURE == get_options(argc, argv, cmd_options, &parameters))
  {
    return EXIT_FAILURE;
  }

  // shared memory variables
  int shmid;

  // create shared memory
  if (-1 == (shmid = create_shm(SHMKEY, sizeof(SysClock))))
  {
    printf("Failed to create shared memory\n");
    return EXIT_FAILURE;
  }

  // message queue variables
  int msqid;
  key_t msqkey;
  Msg_Buffer snd_buffer;
  Msg_Buffer rcv_buffer;

  // get message queue key
  if (-1 == (msqkey = get_message_queue_key(msq_file)))
  {
    printf("Failed to get msq key\n");
    return EXIT_FAILURE;
  }

  // attach message queue
  if (-1 == (msqid = create_message_queue(msqkey)))
  {
    printf("failed to attach msq\n");
    return EXIT_FAILURE;
  }

  // attach shared memory
  SysClock *mainClock = (SysClock *)(shmat(shmid, 0, 0));

  // initialize clock
  set_clock(mainClock, 0, 0);

  int blockedProcess = 0;
  // create process table
  PCB processTable[p_table_size];
  initialize_process_table(processTable, p_table_size);

  int processIndex = 0;
  int running_index = 0;
  int childrenCompleted = 0;
  childrenToLaunch = parameters.proc;

  unsigned launch_interval_nano = parameters.launchInt * MILLION;
  pid_t pid;
  fd = fopen(parameters.logfile, "w+");

  SysClock unblockTime = {0};
  // main loop
  while (1)
  {
    //  if process in block queue
    if (blockedProcess && (currentSimul < parameters.simul))
    { //  can blocked process unblock
      if (a_greaterThanEqual_b(*mainClock, unblockTime))
      {
        
        //  add blocked process to: mlfq
        add_process_to_level(blockedQueue[blockedQueueHead], &mlfq, 0);
        
        // find index of process in process table
        int b_pid = blockedQueue[blockedQueueHead]->pid;
        int blockedProcessIndex = find_process_index(processTable, b_pid, p_table_size);
        
        //  removing process from blocked queue
        blockedQueue[blockedQueueHead] = NULL;
        // update blocked queue head
        blockedQueueHead = (blockedQueueHead + 1) % blockedTableSize;
        
        //  update: process table blocked: 0
        processTable[blockedProcessIndex].blocked = 0;
        if (blockedQueueHead == blockedQueueTail)
        {
          blockedProcess = 0;
        }
        else
        {
          set_clock(&unblockTime, blockedQueue[blockedQueueHead]->eventBlockedUntilSec, blockedQueue[blockedQueueHead]->eventBlockedUntilNano);
        }

        //  update var: dispatch timer:increment(unblock time)
        increment_time(mainClock, unblockTimeNano, 0);
        print_status_update_on_time(fd, processTable, *mainClock, argv[0], p_table_size);
        
        //  update var: wait timer: increment(time process was in blocked queue)
        unsigned waitSeconds = (mainClock->sec - (processTable[blockedProcessIndex].eventBlockedUntilSec - 1));
        unsigned waitNano = (mainClock->nano - processTable[blockedProcessIndex].eventBlockedUntilNano);
        if (0 > waitNano)
        {
          waitNano = -waitNano;
        }
        
        increment_time(&waitTime, waitNano, waitSeconds);

        //  update var: current running process
        currentSimul += 1;
        
        // TODO: log unblock message
        log_unblocking_process_message(fd, processTable[blockedProcessIndex].pid, *mainClock, argv[0]);
      }
    }
    // check if we can launch a new process
    if ((currentSimul < parameters.simul) && childrenToLaunch)
    { // check the launch interval
      if (a_greaterThanEqual_b(*mainClock, launchClock))
      { // create new process

        unsigned processRunTimeSec = (unsigned)get_random(0, parameters.limit);
        unsigned processRunTimeNano = (unsigned)get_random(0, BILLION);
        expectedProcessRunTimeNano += (processRunTimeSec * BILLION) + processRunTimeNano;
        sprintf(seconds, "%u", processRunTimeSec);
        sprintf(nano, "%u", processRunTimeSec);
        user_args[1] = seconds;
        user_args[2] = nano;
        pid = fork();
        if (0 == pid)
        {
          execlp(user_args[0], user_args[0], user_args[1], user_args[2], NULL);
        }
        else
        {
          childrenToLaunch -= 1;
          currentSimul += 1;
          processIndex = get_empty_process(processTable, processIndex, p_table_size);
          if (-1 == processIndex)
          {
            fprintf(stderr, "%s\n", "process table is full exiting...");
            break;
          }
          increment_time(&launchClock, launch_interval_nano, 0);
          add_process_to_table(processTable, processIndex, pid, *mainClock);
          // check process table for next unoccupied
          
        }
        add_new_process_to_mlfq(&processTable[processIndex], &mlfq);
        increment_time(mainClock, newProcessTimeNano, 0);
        print_status_update_on_time(fd, processTable, *mainClock, argv[0], p_table_size);
        increment_time(&dispatchTime, newProcessTimeNano, 0);  

        // TODO: log new process creation
        log_process_generation_message(fd, processTable[processIndex].pid, 0, *mainClock, argv[0]);
      }
    }

    PCB runningProcess = {0};
    int level = get_next_process_from_mlfq(&runningProcess, &mlfq);
    increment_time(mainClock, dispatchTimeNano, 0);
    print_status_update_on_time(fd, processTable, *mainClock, argv[0], p_table_size);
    increment_time(&dispatchTime, dispatchTimeNano, 0);
    
    int processTimeNano;
    if (-1 < level)
    {
      int processTimeSlice = ((int)(pow(2, level)) * (10 * MILLION));
      // log process being dispatched
      log_dispatched_process_message(fd, runningProcess.pid, level, *mainClock, argv[0]);
      // log dispatch time
      log_dispatch_time_message(fd, DISPATCH_TIME, argv[0]);
      
      // log sending message
      log_send_message(fd, runningProcess.pid, *mainClock, argv[0]);

      // send message to child
      snd_buffer.mtype = runningProcess.pid;
      snd_buffer.message = processTimeSlice;
      send_message(msqid, &snd_buffer);

      // receive message to child
      int rcv = msgrcv(msqid, &rcv_buffer, sizeof(Msg_Buffer), getpid(), 0);
      int processTimeUsed = rcv_buffer.message;
      // log receiving message
      if (processTimeUsed == snd_buffer.message)
      { // increment timers and log message
        increment_time(mainClock, processTimeUsed, 0);
        log_receive_message(fd, runningProcess.pid, processTimeUsed, argv[0]);
        
        increment_time(&processRunTime, processTimeSlice, 0);

        // used entire time slice will need to move to next level
        int runningIndex = find_process_index(processTable, runningProcess.pid, p_table_size);
        if (2 <= level) {level = 2;} else {level += 1;}
        add_process_to_level(&processTable[runningIndex], &mlfq, level);

        // log used entire time quantum 
        log_moving_process_message(fd, runningProcess.pid, level, argv[0]);
      }
      else if (rcv_buffer.message > 0)
      { // increment timers and log message
        processTimeUsed = rcv_buffer.message;
        
        increment_time(mainClock, processTimeUsed, 0);
        print_status_update_on_time(fd, processTable, *mainClock, argv[0], p_table_size);
        
        log_receive_message(fd, runningProcess.pid, processTimeUsed, argv[0]);

        increment_time(&processRunTime, processTimeUsed, 0);

        // increment number of blocked processes
        totalBlockedProcesses += 1;

        // process was blocked move to blocked queue
        running_index = find_process_index(processTable, runningProcess.pid, p_table_size);
        blockedQueue[blockedQueueTail] = &processTable[running_index];
        blockedQueueTail = (blockedQueueTail + 1) % blockedTableSize;

        // update the process table
        processTable[running_index].blocked = 1;
        processTable[running_index].eventBlockedUntilNano = mainClock->nano;
        processTable[running_index].eventBlockedUntilSec = mainClock->sec + 1;

        if (blockedProcess == 0)
        {
          set_clock(&unblockTime, blockedQueue[blockedQueueHead]->eventBlockedUntilSec, blockedQueue[blockedQueueHead]->eventBlockedUntilNano);
          blockedProcess = 1;
        }

        // process is block reduce currently running processes
        currentSimul -= 1;

        // log did not used entire time quantum
        log_partial_time_slice_used_message(fd, argv[0]);
        // log blocked process
        log_blocked_process_message(fd, runningProcess.pid, argv[0]);
      }
      else
      { // process is terminating
        if (0 == processTimeUsed)
        { // process time is over called no longer running process
          processTimeUsed = spinTimeNano;
        }
        else
        { // process is self terminating early
          processTimeUsed = -(processTimeUsed);
        }
        increment_time(mainClock, processTimeUsed, 0);
        print_status_update_on_time(fd, processTable, *mainClock, argv[0], p_table_size);
        
        increment_time(&processRunTime, processTimeUsed, 0);

        SysClock startClock;
        set_clock(&startClock, runningProcess.startSeconds, runningProcess.startNano);
        actualProcessRunTimeNano += time_diff_nano(*mainClock, startClock);

        // finish termination of process
        // wait for termination
        wait(0);

        // update proccess table
        running_index = find_process_index(processTable, runningProcess.pid, p_table_size);
        remove_process_from_table(processTable, running_index);

        processesCompleted += 1;
        currentSimul -= 1;

        // TODO: log terminating process
        log_receive_message(fd, runningProcess.pid, processTimeUsed, argv[0]);
        log_partial_time_slice_used_message(fd, argv[0]);
        log_termination_message(fd, runningProcess.pid, argv[0]);
      }
    }
    else
    { // no running processes
      // spin once
      increment_time(mainClock, spinTimeNano, 0);
      print_status_update_on_time(fd, processTable, *mainClock, argv[0], p_table_size);
      
      increment_time(&spinTime, spinTimeNano, 0);
    }

    // check if all processes have ended
    if (processesCompleted == parameters.proc)
    {
      // all processes completed exit loop
      break;
    }

  } // end while (RUN)

  // check if signal ended looped
  if (1 == interrupted)
  {
    // sighandler ended loop send SIGTERM to children
    for (int i = 0; i < p_table_size; i++)
    {
      if (1 == processTable[i].occupied)
      {
        kill(processTable[i].pid, SIGTERM);
        waitpid(processTable[i].pid, NULL, 0);
        remove_process_from_table(processTable, i);
        // processTable[i].occupied = 0;
      }
    }
  }

  unsigned long long totalWaitTimeNano = convert_to_nano(waitTime);
  unsigned long long totalSpinTimeNano = convert_to_nano(spinTime);
  unsigned long long totalDispatchTimeNano = convert_to_nano(dispatchTime);
  unsigned long long totalProcessRunTimesNano = convert_to_nano(processRunTime);
  unsigned long long totalRunTimeNano = convert_to_nano(*mainClock);

  unsigned long long totalProcessTime =  actualProcessRunTimeNano - totalWaitTimeNano - dispatchTimeNano;
  double avgWait = (double)totalProcessTime / (double)parameters.proc;

  double avgCPU = (double)totalProcessRunTimesNano / (double)totalRunTimeNano;
  double avgBlockedWait = (double)totalWaitTimeNano / (double)totalBlockedProcesses;
  printf("\n");
  printf("On Average wait time of a process was %.2f nano seconds per process.\n", avgWait);
  printf("Average CPU utilization was %.2f\n", avgCPU);
  printf("Processes were blocked %d times, ", totalBlockedProcesses);
  if (totalBlockedProcesses == 0) totalBlockedProcesses = 1;
  printf("On Average wait time of a blocked process was %.2f nano seconds per process.\n", avgBlockedWait);
  printf("Total Spin time %u:%09u\n", spinTime.sec, spinTime.nano);

  fclose(fd);

  if (-1 == shmdt(mainClock))
  {
    perror("shmdt failed to detach shared memory");
  }

  if (-1 == shmctl(shmid, IPC_RMID, NULL))
  {
    perror("shmctl failed to remove id.");
  }

  if (-1 == msgctl(msqid, IPC_RMID, NULL))
  {
    perror("msgctl failed to remove message queue.");
  }

  return EXIT_SUCCESS;
}

// signal handler handler
static void myhandler(int s)
{
  // handler will end loop
  int errsave;
  errsave = errno;
  interrupted = 1;
  errno = errsave;
}

// catch interrupts
static int setupinterrupt(void)
{ /* set up myhandler for SIGPROF */
  struct sigaction act;
  act.sa_handler = myhandler;
  act.sa_flags = 0;
  return (sigemptyset(&act.sa_mask) || sigaction(SIGINT, &act, NULL) || sigaction(SIGPROF, &act, NULL));
}

// set up time for program run time
static int setupitimer(void)
{ /* set ITIMER_PROF for 2-second intervals */
  struct itimerval value;
  value.it_interval.tv_sec = RunT;
  value.it_interval.tv_usec = 0;
  value.it_value = value.it_interval;
  return (setitimer(ITIMER_PROF, &value, NULL));
}
