#include "../common.h"
#include <gengraph/comput/misc.h>


int main(int argc, char * argv[])
{
  (void)argc;
  InitTest("-output");
  // ChangeMainSeed(0ul);


  uint64_t seed = RAND64();
  char seedStr[32];
  sprintf(seedStr, "%" PRIu64, seed);


  #define MAX_ARGS 20
  struct {
    char const * cmd[MAX_ARGS];
    char const * filename;
  } graphCmds[] = {
    { { "random", "20", ".15" }, "graph-output.gg" },
    { { "ring", "50", "8", "5", "9", "." }, "graph-output.list" },
    { { "grid", "5", "5", "5", ".", "-format", "vertex", "124" }, "graph-output-vertex.txt" },
    { { "random", "20", ".15" }, "graph-output.mat" },
    { { "random", "20", ".15" }, "graph-output.smat" },
    { { "gabriel", "30" }, "graph-output.pos" },
    { { "random", "20", ".15" }, "graph-output.gv" },
    { { "random", "20", ".15" }, "graph-output.html" },
    { { "gabriel", "30" }, "graph-output.tex" },
    { { "random", "20", ".15" }, "graph-output.gml" },
    { { "random", "20", ".15" }, "graph-output.graphml" },
    { { "random", "20", ".15" }, "graph-output.tgf" },
    { { "random", "20", ".15" }, "graph-output.pdf" },
    { { "random", "20", ".15" }, "graph-output.png" },
  };

  for (size_t i = 0; i < array_len(graphCmds); ++i) {
    fixed_str filename = ChangeFilename(argv[0], graphCmds[i].filename);

    char const * ggArgv[MAX_ARGS * 2] = { "gengraph", "-main-seed", seedStr, "-format", "auto" };
    size_t nbArgs = 0; // nombre d'arguments
    while (nbArgs < MAX_ARGS && graphCmds[i].cmd[nbArgs] != NULL) ++nbArgs;
    hm_memcpy(ggArgv + 5, graphCmds[i].cmd, nbArgs);

    // on teste juste que les écritures de graphes ne causent pas de plantage,
    // en combinant les options -directed, -fast, -vsize deg et -header, activées ou non
    for (int j = 0; j < 16; ++j) {
      int k = 5 + nbArgs;
      ggArgv[k] = (j & 1) == 1 ? "-directed" : "-undirected";
      ++k;
      if ((j & 2) == 2) {
        ggArgv[k] = "-fast";
        ++k;
      }
      ggArgv[k] = "-vsize";
      k++;
      ggArgv[k] = (j & 4) == 4 ? "deg" : "none";
      ++k;
      ggArgv[k] = (j & 8) == 8 ? "-header" : "-noheader";
      ++k;
      ggArgv[k] = "-output";
      ++k;
      ggArgv[k] = filename.s;
      ++k;
      ARGS.argc = k;
      ARGS.argv = ggArgv;
      ParseArgs(1, ARGS.argc);
      assert(QSTACK.cur == -1);
    }
  }


  DeinitTest();
}
