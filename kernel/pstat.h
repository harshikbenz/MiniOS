#ifndef XV6_PSTAT_H
#define XV6_PSTAT_H

// Shared with user programs. Only SLEEPING through ZOMBIE are returned.
enum procstate { UNUSED, USED, SLEEPING, RUNNABLE, RUNNING, ZOMBIE };

enum policy { BASELINE, PRIORITY, MLFQ, LOTTERY };
#define MAX_TICKETS 1000
#define BOOST_INTERVAL 64
#define MAX_PRIORITY 31

struct pstat {
  int priority;
  int tickets;
  int level, used, boosts;
  uint runtime;
  uint64 dispatches;
  int pid;
  enum procstate state;
  char name[16];
};

#endif
