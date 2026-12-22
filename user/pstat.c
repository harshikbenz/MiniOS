#include "kernel/types.h"
#include "kernel/param.h"
#include "kernel/pstat.h"
#include "user/user.h"

static struct pstat rows[NPROC];
static char *states[] = {
  [SLEEPING] = "SLEEPING",
  [RUNNABLE] = "RUNNABLE",
  [RUNNING] = "RUNNING",
  [ZOMBIE] = "ZOMBIE",
};

int
main(void)
{
  int n = getpstat(rows, NPROC);
  if (n < 0) {
    fprintf(2, "pstat: snapshot failed\n");
    exit(1);
  }
  printf("PID\tSTATE\t\tDISPATCHES\tNAME\n");
  for (int i = 0; i < n; i++) {
    struct pstat *p = &rows[i];
    printf("%d\t%s%s%lu\t\t%s\n", p->pid, states[p->state],
           strlen(states[p->state]) < 8 ? "\t\t" : "\t", p->dispatches, p->name);
  }
  exit(0);
}
