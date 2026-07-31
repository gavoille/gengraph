#include "../common.h"
#include <gengraph/algos/algos.h>


int main(int argc, char * argv[])
{
  (void)argc;
  InitTest("[ ] / [open / [before");
  // ChangeMainSeed(0ul);


  EnsureGroupSeps(0, {});

  Run("null", "[", "null", "null");
  EnsureGroupSeps(3, { { .type = GROUP_OPENING, .pos = 1 } });

  Run("null", "]");
  EnsureGroupSeps(4, { { .type = GROUP_OPENING, .pos = 1 }, { .type = GROUP_CLOSING, .pos = 4 } });

  Run("[", "null", "null", "]");
  EnsureGroupSeps(6, {
      { .type = GROUP_OPENING, .pos = 1 }, { .type = GROUP_CLOSING, .pos = 4 },
      { .type = GROUP_OPENING, .pos = 4 }, { .type = GROUP_CLOSING, .pos = 6 },
    });

  Run("-dup");
  EnsureGroupSeps(8, {
      { .type = GROUP_OPENING, .pos = 1 }, { .type = GROUP_CLOSING, .pos = 4 },
      { .type = GROUP_OPENING, .pos = 4 }, { .type = GROUP_CLOSING, .pos = 6 },
      { .type = GROUP_OPENING, .pos = 6 }, { .type = GROUP_CLOSING, .pos = 8 },
    });

  Run("-discard", "-discard", "-discard");
  EnsureGroupSeps(1, {});

  Run("random", "10", ".5", "random", "15", ".4", "[before", "2", "random", "20", ".3", "]", "-dup");
  EnsureGroupSeps(7, {
      { .type = GROUP_OPENING, .pos = 1 }, { .type = GROUP_CLOSING, .pos = 4 },
      { .type = GROUP_OPENING, .pos = 4 }, { .type = GROUP_CLOSING, .pos = 7 },
    });

  fixed_str filename = ChangeFilename(argv[0], "group-{}.txt");
  Run("-output", filename.s);
  EnsureGroupSeps(4, { { .type = GROUP_OPENING, .pos = 1 }, { .type = GROUP_CLOSING, .pos = 4 } });

  Run("load+", filename.s);
  EnsureGroupSeps(7, {
      { .type = GROUP_OPENING, .pos = 1 }, { .type = GROUP_CLOSING, .pos = 4 },
      { .type = GROUP_OPENING, .pos = 4 }, { .type = GROUP_CLOSING, .pos = 7 },
    });

  Run("[open");
  EnsureGroupSeps(7, { { .type = GROUP_OPENING, .pos = 1 }, { .type = GROUP_CLOSING, .pos = 4 }, { .type = GROUP_OPENING, .pos = 4 } });

  assert(IsSameGraph(QSTACK.stack[1], QSTACK.stack[4]));
  assert(IsSameGraph(QSTACK.stack[2], QSTACK.stack[5]));
  assert(IsSameGraph(QSTACK.stack[3], QSTACK.stack[6]));

  Run("]", "-discard", "-discard");
  EnsureGroupSeps(1, {});

  Run("-discard", "[", "[", "empty", "1", "empty", "2");
  EnsureGroupSeps(2, { { .type = GROUP_OPENING, .pos = 0 }, { .type = GROUP_OPENING, .pos = 0 } });

  Run("]");
  EnsureGroupSeps(2, { { .type = GROUP_OPENING, .pos = 0 }, { .type = GROUP_OPENING, .pos = 0 }, { .type = GROUP_CLOSING, .pos = 2 } });

  Run("-op", "union-d");
  EnsureGroupSeps(1, { { .type = GROUP_OPENING, .pos = 0 } });

  Run("empty", "3", "empty", "4", "[before", "1");
  EnsureGroupSeps(3, { { .type = GROUP_OPENING, .pos = 0 }, { .type = GROUP_OPENING, .pos = 2 } });

  Run("empty", "5", "empty", "6", "]", "-op", "union-d", "]", "-op", "union-d");
  EnsureGroupSeps(1, {});

  query * Q = QSTACK.stack[QSTACK.cur];
  QueryInit(Q);
  assert(Q->n == 21);
  ClearStacks();


  DeinitTest();
}
