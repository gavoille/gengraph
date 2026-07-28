#include "../common.h"
#include <gengraph/graph.h>
#include <gengraph-cli/command/query.h>


#define VERBOSE 0


void TestQueryConfigs(char const * title, command_config const confs[], size_t confsLen)
{
  (void)title;
#if VERBOSE >= 1
  printf("  %s\n", title);
#endif
  for (size_t i = 0; i < confsLen; ++i) {
    if (confs[i].notReady) {
#if VERBOSE >= 1
      printf("    QueryConfig, ignoring %zu/%zu “%s”.\n", i, confsLen, confs[i].names[0]);
#endif
      continue;
    }
#if VERBOSE >= 1
    printf("    QueryConfig, testing %zu/%zu “%s”... ", i, confsLen, confs[i].names[0]);
#endif
    for (size_t j = 0; j < 5; ++j) {
#if VERBOSE >= 1
      printf("%zu ", j);
      fflush(stdout);
#endif
      command_data C = CommandParamsAutoGen(confs[i]);
      query * Q = CommandData2Query(&C);
      //if (confsLen == 112 && i == 106 && j == 3) PrintQueryParam(Q, 6);
      if (Q->isGroup) {
        for (size_t j = 0; j < Q->param.QLen; ++j) {
          query * subQ = Q->param.Q[j];
          graph * G = GenQueryGraph(subQ);
          free_graph(G);
        }
        free_query(Q);
      } else {
        graph * G = GenQueryGraph(Q);
        free_graph(G);
        free_query(Q);
      }
    }
#if VERBOSE >= 1
    printf("OK\n");
#endif
  }
}


int main(void)
{
  InitTest("QueryConfig");
  // ChangeMainSeed(0ul);


  TestQueryConfigs("Base graphs", baseGraphConfs, baseGraphConfsLen);
  TestQueryConfigs("Compound graphs", compoundGraphConfs, compoundGraphConfsLen);


  DeinitTest();
}
