#include <stdio.h>
#include <stdbool.h>
#include <string.h>


int main(int argc, char * argv[])
{
#ifdef __GLIBC__
  if (__GLIBC__ < 2 || (__GLIBC__ == 2 && __GLIBC_MINOR__ < 36)) {
    bool cflags = false, libs = false;
    for (int argNum = 1; argNum < argc; ++argNum) {
      if (strcmp(argv[argNum], "--cflags") == 0) cflags = true;
      if (strcmp(argv[argNum], "--libs") == 0) libs = true;
    }
    if (cflags) printf("-isystem /usr/include/bsd -DLIBBSD_OVERLAY\n");
    if (libs) printf("-lbsd\n");
  }
#endif
}
