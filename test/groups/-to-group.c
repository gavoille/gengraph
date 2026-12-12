#include "../common.h"


int main(void)
{
  InitTest("-to-group");
  // ChangeMainSeed(0ul);


  EnsureGroupSeps(0, {});

  Run("null", "[", "-grp-id", "25", "]", "[", "null", "null", "-grp-id", "8", "]", "[", "null", "-grp-id", "69", "]");
  EnsureGroupSeps(4, {
      { .type = GROUP_OPENING, .pos = 1 }, { .type = GROUP_CLOSING, .pos = 1 },
      { .type = GROUP_OPENING, .pos = 1 }, { .type = GROUP_CLOSING, .pos = 3 },
      { .type = GROUP_OPENING, .pos = 3 }, { .type = GROUP_CLOSING, .pos = 4 },
    });

  Run("null", "-to-group", "8");
  EnsureGroupSeps(5, {
      { .type = GROUP_OPENING, .pos = 1 }, { .type = GROUP_CLOSING, .pos = 1 },
      { .type = GROUP_OPENING, .pos = 1 }, { .type = GROUP_CLOSING, .pos = 4 },
      { .type = GROUP_OPENING, .pos = 4 }, { .type = GROUP_CLOSING, .pos = 5 },
    });

  Run("null", "-to-group", "25");
  EnsureGroupSeps(6, {
      { .type = GROUP_OPENING, .pos = 1 }, { .type = GROUP_CLOSING, .pos = 2 },
      { .type = GROUP_OPENING, .pos = 2 }, { .type = GROUP_CLOSING, .pos = 5 },
      { .type = GROUP_OPENING, .pos = 5 }, { .type = GROUP_CLOSING, .pos = 6 },
    });

  Run("null", "-to-group", "69");
  EnsureGroupSeps(7, {
      { .type = GROUP_OPENING, .pos = 1 }, { .type = GROUP_CLOSING, .pos = 2 },
      { .type = GROUP_OPENING, .pos = 2 }, { .type = GROUP_CLOSING, .pos = 5 },
      { .type = GROUP_OPENING, .pos = 5 }, { .type = GROUP_CLOSING, .pos = 7 },
    });

  Run("-discard", "-discard", "-discard", "-discard");


  DeinitTest();
}
