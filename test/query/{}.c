#include "../common.h"


int main(int argc, char * argv[])
{
  InitTest("{}");
  // ChangeMainSeed(0ul);


  Run("null", "{", "null", "null");
  assert(QSTACK.cur == 3);

  Run("null", "}");
  assert(QSTACK.cur == 4);

  Run("-dup");
  assert(QSTACK.cur == 7);

  Run("-discard", "-discard");
  assert(QSTACK.cur == 1);

  Run("random", "10", ".5", "random", "15", ".4", "{before", "2", "random", "20", ".3", "}", "-dup");
  assert(QSTACK.cur == 7);

  fixed_str filename = ChangeFilename(argv[0], "group-{}.txt");
  Run("-output", filename.s);
  assert(QSTACK.cur == 4);

  Run("load+", filename.s);
  assert(QSTACK.cur == 7);

  EnsureSameGraph(QSTACK.stack[2], QSTACK.stack[5], true);
  EnsureSameGraph(QSTACK.stack[3], QSTACK.stack[6], true);
  EnsureSameGraph(QSTACK.stack[4], QSTACK.stack[7], true);

  Run("-discard", "-discard");
  assert(QSTACK.cur == 1);

  Run("-discard");


  DeinitTest();
}
