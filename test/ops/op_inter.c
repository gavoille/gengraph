#include "../common.h"


void Ensure2QueriesAreSame(void)
{
  assert(QSTACK.cur == 2);

  query * Q1 = QSTACK.stack[1],
    * Q2 = QSTACK.stack[2];
  QueryInit(Q1);
  QueryInit(Q2);

  EnsureSameGraph(Q1, Q2);

  QueryEnd(Q2);
  QueryEnd(Q1);
  PopLastQuery(Q2, NULL);
  PopLastQuery(Q1, NULL);
}


int main(void)
{
  InitTest("-op inter");
  // ChangeMainSeed(0ul);


  Run("mesh", "4", "4", "cycle", "16", "-op", "inter", "-fast");
  Run("{", "@", "path", "4", "@times", "4", "}", "-op", "union-d", "-fast");

  Ensure2QueriesAreSame(); // -op inter vs -op union-d


  Run("random", "25", ".4", "-dup", "{before", "1", "clique", "30", "}", "-op", "inter");

  Ensure2QueriesAreSame(); // random vs -op inter


  Run("empty", "20", "-dup", "{before", "1", "random", "25", ".4", "}", "-op", "inter");

  Ensure2QueriesAreSame(); // empty vs -op inter


  DeinitTest();
}
