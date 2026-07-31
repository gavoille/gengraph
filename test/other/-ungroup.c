#include "../common.h"


int main(void)
{
  InitTest("-ungroup / ]ungroup");
  // ChangeMainSeed(0ul);


  EnsureGroupSeps(0, {});

  Run("null", "[", "null", "null", "null", "]", "null", "null", "[", "null", "]");
  EnsureGroupSeps(7, {
      { .type = GROUP_OPENING, .pos = 1 }, { .type = GROUP_CLOSING, .pos = 4 },
      { .type = GROUP_OPENING, .pos = 6 }, { .type = GROUP_CLOSING, .pos = 7 },
    });

  Run("-ungroup");
  EnsureGroupSeps(7, { { .type = GROUP_OPENING, .pos = 1 }, { .type = GROUP_CLOSING, .pos = 4 } });

  Run("-ungroup");
  EnsureGroupSeps(7, {});

  Run("[before", "7", "]", "-discard");
  EnsureGroupSeps(0, {});

  Run("[", "null", "[", "null", "null", "]", "null");
  EnsureGroupSeps(4, { { .type = GROUP_OPENING, .pos = 0 }, { .type = GROUP_OPENING, .pos = 1 }, { .type = GROUP_CLOSING, .pos = 3 } });

  Run("-ungroup");
  EnsureGroupSeps(4, { { .type = GROUP_OPENING, .pos = 0 } });

  Run("]", "-ungroup");
  EnsureGroupSeps(4, {});

  Run("[before", "4", "]", "-discard");
  EnsureGroupSeps(0, {});

  Run("null", "null", "[", "null", "empty", "1", "-filter", "order", "0", ".", "]ungroup");
  EnsureGroupSeps(3, {});

  Run("-discard", "-discard", "-discard");


  DeinitTest();
}
