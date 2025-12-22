#include "../common.h"


int main(int argc, char * argv[])
{
  InitTest("-ungroup");
  // ChangeMainSeed(0ul);


  EnsureGroupSeps(0, {});

  Run("null", "[", "null", "null", "null", "]", "null", "null", "[", "null", "]");
  EnsureGroupSeps(7, { { GROUP_OPENING, 1 }, { GROUP_CLOSING, 4 }, { GROUP_OPENING, 6 }, { GROUP_CLOSING, 7 } });

  Run("-ungroup");
  EnsureGroupSeps(7, { { GROUP_OPENING, 1 }, { GROUP_CLOSING, 4 } });

  Run("-ungroup");
  EnsureGroupSeps(7, {});

  Run("[before", "7", "]", "-discard");
  EnsureGroupSeps(0, {});

  Run("[", "null", "[", "null", "null", "]", "null");
  EnsureGroupSeps(4, { { GROUP_OPENING, 0 }, { GROUP_OPENING, 1 }, { GROUP_CLOSING, 3 } });

  Run("-ungroup");
  EnsureGroupSeps(4, { { GROUP_OPENING, 0 } });

  Run("]", "-ungroup");
  EnsureGroupSeps(4, {});

  Run("[before", "4", "]", "-discard");
  EnsureGroupSeps(0, {});

  Run("null", "null", "[", "null", "empty", "1", "-filter", "order", "0", ".", "]ungroup");
  EnsureGroupSeps(3, {});

  Run("-discard", "-discard", "-discard");


  DeinitTest();
}
