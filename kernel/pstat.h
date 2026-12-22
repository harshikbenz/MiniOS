#ifndef XV6_PSTAT_H
#define XV6_PSTAT_H

// Shared with user programs. Only SLEEPING through ZOMBIE are returned.
enum procstate { UNUSED, USED, SLEEPING, RUNNABLE, RUNNING, ZOMBIE };

enum policy { BASELINE, PRIORITY };
#define MAX_PRIORITY 31

struct pstat {
  int priority;
  uint64 dispatches;
  int pid;
  enum procstate state;
  char name[16];
};

#endif
