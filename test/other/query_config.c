#include "../common.h"
#include <gengraph/graph.h>
#include <gengraph/algos/algos.h>
#include <gengraph-cli/command/configs.h>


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
    for (int j = 0; j < 5; ++j) {
#if VERBOSE >= 1
      printf("%d ", j);
      fflush(stdout);
#endif
      command_data C = CommandParamsAutoGen(confs[i]);
      query * Q = CommandData2Query(&C);
      {
        query * Q1 = clone_query(Q),
          * Q2 = clone_query(Q);
        Q2->fast = true;
        EnsureSameQuery(Q1, Q2);
        free_query(Q1);
        free_query(Q2);
      }
      for (int k = 2; k < 8; ++k) {
        query * Q1 = clone_query(Q);
        Q1->fast = (k & 1) != 0 ? true : false;
        Q1->directed = (k & 2) != 0 ? !Q1->directed : Q1->directed;
        Q1->loop = (k & 4) != 0 ? !Q1->loop : Q1->loop;
        if (Q1->isGroup) {
          Q1->methods(Q1);
          for (size_t Qnum = 0; Qnum < Q1->param.QLen; ++Qnum) {
            graph * G1 = GenQueryGraph(Q1->param.Q[Qnum]);
            free_graph(G1);
          }
        } else {
          graph * G1 = GenQueryGraph(Q1);
          free_graph(G1);
        }
        free_query(Q1);
      }
      free_query(Q);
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
