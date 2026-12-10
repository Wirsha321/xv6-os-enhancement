#define SBRK_ERROR ((char *)-1)

struct stat;


struct sleepstats {
  int sleeps;
  int wakeups;
};

struct meminfo {
  uint64 process_mem;
  uint64 free_mem;
};

struct pinfo {
  int pid;
  int ppid;
  int state;
  char name[16];
};


struct procinfo {
  int pid;
  int priority;
};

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
char *sys_sbrk(int, int);
int pause(int);
int uptime(void);
int sync(void);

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

int getcputicks(void);
int getpriority(void);
int getprocinfo(struct procinfo *);

int setpriority(int);
int setschedpolicy(int);
int getsyscallcount(void);
int settickets(int);
int setaffinity(int);
int getaffinity(void);
int shmget(int key);
uint64 shmat(int id);
int shmdt(uint64 addr);

int getsleepstats(struct sleepstats *);
int getmeminfo(struct meminfo *);
int getproctree(struct pinfo *, int);