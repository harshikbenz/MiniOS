#define SBRK_ERROR ((char *)-1)

struct stat;
struct pstat;
struct memstat;
struct event;

// system calls
int fork(void);
int exit(int) __attribute__((noreturn));
int wait(int *);
int pipe(int *);
int write(int, const void *, int);
int read(int, void *, int);
int close(int);
int kill(int);
int exec(const char *, char **);
int open(const char *, int);
int mknod(const char *, short, short);
int unlink(const char *);
int fstat(int fd, struct stat *);
int link(const char *, const char *);
int mkdir(const char *);
int chdir(const char *);
int dup(int);
int getpid(void);
uint64 getdispatches(void);
int getpstat(struct pstat *, int);
char *sys_sbrk(int, int);
int pause(int);
int uptime(void);
int sync(void);

int schedpolicy(int, int);

int setpriority(int);

int schedyield(void);

int settickets(int);

int memstats(struct memstat *);

int semnew(int, int);

int semwait(void);

int semsignal(void);

int semclose(void);

void *shmattach(void);

int shmdetach(void);

void *mapfile(int);

int unmapfile(void);

int tracectl(int);

int traceread(struct event *);

uint64 traceclock(void);

// ulib.c
int stat(const char *, struct stat *);
char *strcpy(char *, const char *);
void *memmove(void *, const void *, int);
char *strchr(const char *, char c);
int strcmp(const char *, const char *);
char *gets(char *, int max);
uint strlen(const char *);
void *memset(void *, int, uint);
int atoi(const char *);
int memcmp(const void *, const void *, uint);
void *memcpy(void *, const void *, uint);
char *sbrk(int);
char *sbrklazy(int);

// printf.c
void fprintf(int, const char *, ...) __attribute__((format(printf, 2, 3)));
void printf(const char *, ...) __attribute__((format(printf, 1, 2)));

// umalloc.c
void *malloc(uint);
void free(void *);
