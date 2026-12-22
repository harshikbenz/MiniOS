#ifndef XV6_PSTAT_H
#define XV6_PSTAT_H

// Shared with user programs. Only SLEEPING through ZOMBIE are returned.
enum procstate { UNUSED, USED, SLEEPING, RUNNABLE, RUNNING, ZOMBIE };

struct pstat {
  uint64 dispatches;
  int pid;
  enum procstate state;
  char name[16];
};

#endif
