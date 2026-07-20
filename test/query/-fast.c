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
  (void)argc;
  InitTest("-fast");
  // ChangeMainSeed(0ul);


  uint64_t seed = RAND64();
  char seedStr[32];
  sprintf(seedStr, "%" PRIu64, seed);

  fixed_str outputFilename = ChangeFilename(argv[0], "graph-nonfast.txt"),
    outputFilenameFast = ChangeFilename(argv[0], "graph-fast.txt");


  #define MAX_ARGS 20
  struct {
    char const * cmd[MAX_ARGS];
    bool directed;
  } graphCmds[] = {
    { .cmd = { "ring", "23", "4", "9", "." } },
    { .cmd = { "grid", "3", "4", "5", "." } },
    { .cmd = { "cage", "9", "0", "3", "." } },
    { .cmd = { "crown", "10" } },
    { .cmd = { "half-graph", "12" } },
    { .cmd = { "prime", "50" } },
    { .cmd = { "sum-graph", "20" } },
    { .cmd = { "banana", "4", "2" } },
    { .cmd = { "helm", "6" } },
    { .cmd = { "turan", "12", "4" } },
    { .cmd = { "caterpillar", "20" } },
    { .cmd = { "mikado", "20" } },
    { .cmd = { "random", "30", ".1", "-op", "transpose" }, true },
    { .cmd = { "mesh", "4", "5", "-op", "del-v", ".5" } },
    { .cmd = { "mesh", "4", "5", "-op", "del-v", "-4" } },
    { .cmd = { "random", "15", ".3", "-op", "line-graph" } },
    { .cmd = { "cycle", "4", "-dup", "-op", "subst-v", "0" } },
    { .cmd = { "star", "5", "cycle", "6", "-op", "subst-e", "0", "3" } },
    { .cmd = { "ringarytree", "5", "4", "3", "2" } },
    { .cmd = { "ringarytree", "5", "3", "4", "1" } },
    { .cmd = { "random-permutation", "20" }, true },
    { .cmd = { "for-graph", "i", "0", "10", "1", "j", "i+1", "10", "2", ".", "i * j <> 12", ".", "i", "j" } },
    { .cmd = { "[", "{", "random", "30", ".3", "}times", "3", "]", "-op", "union" } },
    { .cmd = { "[", "{", "random", "30", ".3", "}times", "3", "]", "-op", "union-d" } },
    { .cmd = { "[", "{", "random", "30", ".3", "}times", "3", "]", "-op", "diff" } },
    { .cmd = { "[", "{", "random", "30", ".3", "}times", "3", "]", "-op", "inter" } },
  };

  for (size_t i = 0; i < array_len(graphCmds); ++i) {
    char const * argv[MAX_ARGS * 2] = { "gengraph", "-main-seed", seedStr };
    size_t nbArgs = 0;
    while (nbArgs < MAX_ARGS && graphCmds[i].cmd[nbArgs] != NULL) ++nbArgs;
    hm_memcpy(argv + 3, graphCmds[i].cmd, nbArgs);
    char const * dirStr = graphCmds[i].directed ? "-directed" : "-undirected";

    char const * moreArgs[] = { dirStr, "-noloop", "-output", outputFilename.s };
    hm_memcpy(argv + 3 + nbArgs, moreArgs, array_len(moreArgs));
    ARGS.argc = 3 + nbArgs + array_len(moreArgs);
    ARGS.argv = argv;
    ParseArgs(1, ARGS.argc);
    assert(QSTACK.cur == -1);

    // on fait intervenir -store pour garantir d'utiliser QUERY_EDGE si disponible
    char const * moreArgsFast[] = { "-fast", "-store", "-op", "sort",
      "-op", "loop", "0", dirStr, "-fast", "-output", outputFilenameFast.s };
    hm_memcpy(argv + 3 + nbArgs, moreArgsFast, array_len(moreArgsFast));
    ARGS.argc = 3 + nbArgs + array_len(moreArgsFast);
    ARGS.argv = argv;
    ParseArgs(1, ARGS.argc);
    assert(QSTACK.cur == -1);

    EnsureFilesAreIdentical(outputFilename.s, outputFilenameFast.s);
  }


  DeinitTest();
}
