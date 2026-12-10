#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

int
main(void)
{
  int id;
  uint64 addr;
  volatile int *shared;
  int pid;

  id = shmget(123);
  if (id < 0) {
    printf("shmget failed\n");
    exit(1);
  }

  addr = shmat(id);
  if (addr == (uint64)-1) {
    printf("shmat failed\n");
    exit(1);
  }

  shared = (volatile int *)addr;
  *shared = 100;

  pid = fork();
  if (pid < 0) {
    printf("fork failed\n");
    exit(1);
  }

  if (pid == 0) {
    printf("Child read: %d\n", *shared);
    *shared = 200;
    printf("Child wrote: 200\n");
    exit(0);
  }

  wait(0);

  if (*shared == 200)
    printf("SHMTEST PASSED\n");
  else
    printf("SHMTEST FAILED: parent read %d\n", *shared);

  if (shmdt(addr) < 0)
    printf("shmdt failed\n");

  exit(0);
}
