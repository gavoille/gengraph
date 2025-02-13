#include "../common.h"
#include <gengraph/util/misc.h>
#include <gengraph/algos/algos.h>


#define MAX_ARGS 10


void EnsureFilesAreIdentical(char const * filePath1, char const * filePath2)
{
  FILE * file1 = fopen(filePath1, "rb"),
    * file2 = fopen(filePath2, "rb");
  while (!feof(file1) && !feof(file2)) {
    int c1 = fgetc(file1),
      c2 = fgetc(file2);
    assert(c1 == c2);
  }
  fclose(file1);
  fclose(file2);
}


int main(int argc, char * argv[])
{
  InitTest("-fast");
  // ChangeMainSeed(0);


  uint64_t seed = RAND64();
  char seedStr[32];
  sprintf(seedStr, "%" PRIu64, seed);

  cmd_string outputFilename = GetTestPath(argv[0], "graph.gg"),
    outputFilenameFast = GetTestPath(argv[0], "graph-fast.gg");


  char const * commands[][MAX_ARGS] = {
    { "caterpillar", "20" },
  };
  for (size_t i = 0; i < array_len(commands); ++i) {
    char const * argv[MAX_ARGS + 10] = { "gengraph", "-main-seed", seedStr };
    size_t k = 0; // nombre d'arguments
    while (commands[i][k] != NULL) ++k;

    char const * moreArgs[] = { "-output", outputFilename.s };
    hm_memcpy(argv + 3, commands[i], k);
    hm_memcpy(argv + 3 + k, moreArgs, array_len(moreArgs));
    ARGS.argc = 3 + k + array_len(moreArgs);
    ARGS.argv = argv;
    ParseArgs(1, ARGS.argc);

    char const * moreArgsFast[] = { "-op", "simplify", "-fast", "-output", outputFilenameFast.s };
    hm_memcpy(argv + 3, commands[i], k);
    hm_memcpy(argv + 3 + k, moreArgsFast, array_len(moreArgsFast));
    ARGS.argc = 3 + k + array_len(moreArgsFast);
    ARGS.argv = argv;
    ParseArgs(1, ARGS.argc);

    EnsureFilesAreIdentical(outputFilename.s, outputFilenameFast.s);
  }


  DeinitTest();
}
