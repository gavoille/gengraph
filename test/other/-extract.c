#include "../common.h"


int main(void)
{
  InitTest("-extract / -extract-all / -filter");
  // ChangeMainSeed(0ul);


  EnsureGroupSeps(0, {});

  Run("[", "empty", "5", "empty", "4", "empty", "6", "]");
  EnsureGroupSeps(3, { { .type = GROUP_OPENING, .pos = 0 }, { .type = GROUP_CLOSING, .pos = 3 } });

  Run("-extract", "order", "<6", ".");
  EnsureGroupSeps(3, { { .type = GROUP_OPENING, .pos = 0 }, { .type = GROUP_CLOSING, .pos = 2 } });

  query * Q = QSTACK.stack[QSTACK.cur];
  assert(Q->n == 4);

  Run("-discard", "-discard");


  EnsureGroupSeps(0, {});

  Run("[", "empty", "5", "empty", "4", "empty", "6", "]");
  EnsureGroupSeps(3, { { .type = GROUP_OPENING, .pos = 0 }, { .type = GROUP_CLOSING, .pos = 3 } });

  Run("-extract-all", "order", "<6", ".");
  EnsureGroupSeps(3, {
      { .type = GROUP_OPENING, .pos = 0 }, { .type = GROUP_CLOSING, .pos = 1 },
      { .type = GROUP_OPENING, .pos = 1 }, { .type = GROUP_CLOSING, .pos = 3 },
    });

  query * Q1 = QSTACK.stack[QSTACK.cur - 1],
    * Q2 = QSTACK.stack[QSTACK.cur];
  assert(Q1->n == 5);
  assert(Q2->n == 4);

  Run("-discard", "-discard");


  EnsureGroupSeps(0, {});

  Run("empty", "5", "empty", "4", "empty", "6");
  assert(QSTACK.cur == 2);

  Run("-filter", "order", "<5", ".");
  assert(QSTACK.cur == 0);

  Q = QSTACK.stack[QSTACK.cur];
  assert(Q->n == 4);

  Run("-discard");


  DeinitTest();
}
