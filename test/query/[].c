#include "../common.h"
#include <gengraph/algos/algos.h>


int main(int argc, char * argv[])
{
  InitTest("[ ]");
  // ChangeMainSeed(0ul);


  EnsureGroupSeps(0, {});

  Run("null", "[", "null", "null");
  EnsureGroupSeps(3, { { GROUP_OPENING, 2 } });

  Run("null", "]");
  EnsureGroupSeps(4, { { GROUP_OPENING, 2 }, { GROUP_CLOSING, 5 } });

  Run("[", "null", "null", "]");
  EnsureGroupSeps(6, {
      { GROUP_OPENING, 2 }, { GROUP_CLOSING, 5 },
      { GROUP_OPENING, 5 }, { GROUP_CLOSING, 7 },
    });

  Run("-dup");
  EnsureGroupSeps(8, {
      { GROUP_OPENING, 2 }, { GROUP_CLOSING, 5 },
      { GROUP_OPENING, 5 }, { GROUP_CLOSING, 7 },
      { GROUP_OPENING, 7 }, { GROUP_CLOSING, 9 },
    });

  Run("-discard", "-discard", "-discard");
  EnsureGroupSeps(1, {});

  Run("random", "10", ".5", "random", "15", ".4", "[before", "2", "random", "20", ".3", "]", "-dup");
  EnsureGroupSeps(7, {
      { GROUP_OPENING, 2 }, { GROUP_CLOSING, 5 },
      { GROUP_OPENING, 5 }, { GROUP_CLOSING, 8 },
    });

  fixed_str filename = ChangeFilename(argv[0], "group-{}.txt");
  Run("-output", filename.s);
  EnsureGroupSeps(4, { { GROUP_OPENING, 2 }, { GROUP_CLOSING, 5 } });

  Run("load+", filename.s);
  EnsureGroupSeps(7, {
      { GROUP_OPENING, 2 }, { GROUP_CLOSING, 5 },
      { GROUP_OPENING, 5 }, { GROUP_CLOSING, 8 },
    });

  Run("[open");
  EnsureGroupSeps(7, { { GROUP_OPENING, 2 }, { GROUP_CLOSING, 5 }, { GROUP_OPENING, 5 } });

  assert(IsSameGraph(QSTACK.stack[2], QSTACK.stack[5]));
  assert(IsSameGraph(QSTACK.stack[3], QSTACK.stack[6]));
  assert(IsSameGraph(QSTACK.stack[4], QSTACK.stack[7]));

  Run("]", "-discard", "-discard");
  EnsureGroupSeps(1, {});

  Run("-discard", "[", "[", "empty", "1", "empty", "2");
  EnsureGroupSeps(2, { { GROUP_OPENING, 1 }, { GROUP_OPENING, 1 } });

  Run("]");
  EnsureGroupSeps(2, { { GROUP_OPENING, 1 }, { GROUP_OPENING, 1 }, { GROUP_CLOSING, 3 } });

  Run("-op", "union-d");
  EnsureGroupSeps(1, { { GROUP_OPENING, 1 } });

  Run("empty", "3", "empty", "4", "[before", "1");
  EnsureGroupSeps(3, { { GROUP_OPENING, 1 }, { GROUP_OPENING, 3 } });

  Run("empty", "5", "empty", "6", "]", "-op", "union-d", "]", "-op", "union-d");
  EnsureGroupSeps(1, {});

  query * Q = QSTACK.stack[QSTACK.cur];
  QueryInit(Q);
  assert(Q->n == 21);
  PopLastQuery(Q, NULL);


  DeinitTest();
}
