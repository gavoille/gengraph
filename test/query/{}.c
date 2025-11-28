#include "../common.h"


int main(int argc, char * argv[])
{
  InitTest("{ }");
  // ChangeMainSeed(0ul);


  assert(QSTACK.cur == 0 && QSTACK.grpCur == 0);

  Run("null", "{", "null", "null");
  EnsureGroupStates(3, { { 2, GROUP_OPEN } });

  Run("null", "}");
  EnsureGroupStates(4, { { 2, GROUP_CLOSED }, { 5 } });

  Run("{", "null", "null", "}");
  EnsureGroupStates(6, { { 2, GROUP_CLOSED }, { 5, GROUP_CLOSED }, { 7 } });

  Run("-dup");
  EnsureGroupStates(8, { { 2, GROUP_CLOSED }, { 5, GROUP_CLOSED }, { 7, GROUP_CLOSED }, { 9 } });

  Run("-discard", "-discard", "-discard");
  assert(QSTACK.cur == 1 && QSTACK.grpCur == 0);

  Run("random", "10", ".5", "random", "15", ".4", "{before", "2", "random", "20", ".3", "}", "-dup");
  EnsureGroupStates(7, { { 2, GROUP_CLOSED }, { 5, GROUP_CLOSED }, { 8 } });

  fixed_str filename = ChangeFilename(argv[0], "group-{}.txt");
  Run("-output", filename.s);
  EnsureGroupStates(4, { { 2, GROUP_CLOSED }, { 5 } });

  Run("load+", filename.s);
  EnsureGroupStates(7, { { 2, GROUP_CLOSED }, { 5, GROUP_CLOSED }, { 8 } });

  EnsureSameGraph(QSTACK.stack[2], QSTACK.stack[5], true);
  EnsureSameGraph(QSTACK.stack[3], QSTACK.stack[6], true);
  EnsureSameGraph(QSTACK.stack[4], QSTACK.stack[7], true);

  Run("-discard", "-discard");
  assert(QSTACK.cur == 1 && QSTACK.grpCur == 0);

  Run("-discard", "{", "{", "empty", "1", "empty", "2");
  EnsureGroupStates(2, { { 1, GROUP_OPEN }, { 1, GROUP_OPEN } });

  Run("}");
  EnsureGroupStates(2, { { 1, GROUP_OPEN }, { 1, GROUP_CLOSED }, { 3 } });

  Run("-op", "union-d");
  EnsureGroupStates(1, { { 1, GROUP_OPEN } });

  Run("empty", "3", "empty", "4", "{before", "1");
  EnsureGroupStates(3, { { 1, GROUP_OPEN }, { 3, GROUP_OPEN } });

  Run("empty", "5", "empty", "6", "}", "-op", "union-d", "}", "-op", "union-d");
  assert(QSTACK.cur == 1 && QSTACK.grpCur == 0);

  query * Q = QSTACK.stack[QSTACK.cur];
  QueryInit(Q);
  assert(Q->n == 21);
  QueryEnd(Q);
  PopLastQuery(Q, NULL);


  DeinitTest();
}
