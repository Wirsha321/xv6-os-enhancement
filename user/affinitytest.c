#include "kernel/types.h"
#include "user/user.h"

int
main(void)
{
  int pid, status;

  if (setaffinity(1) < 0 || getaffinity() != 1) {
    printf("AFFINITYTEST: set/get failed\n");
    exit(1);
  }

  if (setaffinity(0) == 0) {
    printf("AFFINITYTEST: invalid mask accepted\n");
    exit(1);
  }

  pid = fork();
  if (pid < 0) {
    printf("AFFINITYTEST: fork failed\n");
    exit(1);
  }

  if (pid == 0) {
    if (getaffinity() != 1) {
      printf("AFFINITYTEST: child did not inherit mask\n");
      exit(1);
    }
    printf("AFFINITYTEST: child inherited CPU mask\n");
    exit(0);
  }

  wait(&status);
  if (status != 0) {
    printf("AFFINITYTEST FAILED\n");
    exit(1);
  }

  printf("AFFINITYTEST PASSED\n");
  exit(0);
}
