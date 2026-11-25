#if defined TEST_ARC4RANDOM

#include <stdint.h>
#include <stdlib.h>

int main(void)
{
  uint32_t randNb = arc4random();
  (void)randNb;
}

#else

#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#ifdef __unix__
  #include <unistd.h>
#endif

int main(int argc, char * argv[])
{
  bool cflags = false, libs = false;
  for (int argNum = 1; argNum < argc; ++argNum) {
    if (strcmp(argv[argNum], "--cflags") == 0) cflags = true;
    if (strcmp(argv[argNum], "--libs") == 0) libs = true;
  }

  if (!cflags && !libs) {
    fprintf(stderr, "Dependencies for GenGraph\n   Only --cflags and --libs options are recognized.\n");
  }

  #if defined _POSIX_VERSION && defined USE_LIBBSD
    if (cflags) printf("-isystem /usr/include/bsd -DLIBBSD_OVERLAY ");
    if (libs) printf("-lbsd ");
  #endif

  #if defined __GNUC__ && __GNUC__ >= 8
    if (cflags) printf("-Wcast-function-type ");
    #if __GNUC__ > 8 || (__GNUC__ == 8 && __GNUC_MINOR__ >= 2)
      if (cflags) printf("-Wno-alloc-size-larger-than -Wno-format-truncation -Wno-format-overflow ");
    #endif
    #if __GNUC__ > 13 || (__GNUC__ == 13 && __GNUC_MINOR__ >= 2)
      if (cflags) printf("-Wno-unused-result ");
    #endif
  #elif defined __clang__
    if (cflags) printf("-Wcast-function-type -Wno-unknown-warning-option ");
  #endif

  printf("\n");
}

#endif
