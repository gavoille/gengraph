#include "../common.h"
#include <gengraph/util/misc.h>
#include <gengraph/algos/algos.h>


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

  cmd_string outputFilename = ChangeFilename(argv[0], "graph.txt"),
    outputFilenameFast = ChangeFilename(argv[0], "graph-fast.txt");


  #define MAX_ARGS 10
  char const * graphCmds[][MAX_ARGS] = {
    { "ring", "23", "4", "9", "." },
    { "grid", "3", "4", "5", "." },
    { "cage", "9", "0", "3", "." },
    { "crown", "10" },
    { "half-graph", "12" },
    { "prime", "50" },
    { "caterpillar", "20" },
    { "mikado", "20" },
    { "mesh", "4", "5", "-op", "del-v", ".5" },
    { "mesh", "4", "5", "-op", "del-v", "-4" },
    { "random", "15", ".3", "-op", "line-graph" },
  };

  for (size_t i = 0; i < array_len(graphCmds); ++i) {
    char const * argv[MAX_ARGS + 10] = { "gengraph", "-main-seed", seedStr };
    size_t k = 0; // nombre d'arguments
    while (k < MAX_ARGS && graphCmds[i][k] != NULL) ++k;

    char const * moreArgs[] = { "-loop", "-output", outputFilename.s };
    hm_memcpy(argv + 3, graphCmds[i], k);
    hm_memcpy(argv + 3 + k, moreArgs, array_len(moreArgs));
    ARGS.argc = 3 + k + array_len(moreArgs);
    ARGS.argv = argv;
    ParseArgs(1, ARGS.argc);
    assert(QSTACK.cur == 0);

    char const * moreArgsFast[] = { "-op", "simplify", "-fast", "-output", outputFilenameFast.s };
    hm_memcpy(argv + 3, graphCmds[i], k);
    hm_memcpy(argv + 3 + k, moreArgsFast, array_len(moreArgsFast));
    ARGS.argc = 3 + k + array_len(moreArgsFast);
    ARGS.argv = argv;
    ParseArgs(1, ARGS.argc);
    assert(QSTACK.cur == 0);

    EnsureFilesAreIdentical(outputFilename.s, outputFilenameFast.s);
  }


  DeinitTest();
}
