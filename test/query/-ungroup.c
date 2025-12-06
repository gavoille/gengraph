#include "../common.h"


int main(int argc, char * argv[])
{
  InitTest("-ungroup");
  // ChangeMainSeed(0ul);


  assert(QSTACK.cur == 0 && QSTACK.grpCur == 0);

  Run("null", "[", "null", "null", "null", "]", "null", "null", "[", "null", "]");
  EnsureGroupStates(7, { { 2, GROUP_CLOSED }, { 5 }, { 7, GROUP_CLOSED }, { 8 } });

  Run("-ungroup");
  EnsureGroupStates(7, { { 2, GROUP_CLOSED }, { 5 } });

  Run("-ungroup");
  assert(QSTACK.cur == 7 && QSTACK.grpCur == 0);

  Run("[before", "7", "]", "-discard");
  assert(QSTACK.cur == 0 && QSTACK.grpCur == 0);

  Run("[", "null", "[", "null", "null", "]", "null");
  EnsureGroupStates(4, { { 1, GROUP_OPEN }, { 2, GROUP_CLOSED }, { 4 } });

  Run("-ungroup");
  EnsureGroupStates(4, { { 1, GROUP_OPEN } });

  Run("]", "-ungroup");
  assert(QSTACK.cur == 4 && QSTACK.grpCur == 0);

  Run("[before", "4", "]", "-discard");
  assert(QSTACK.cur == 0 && QSTACK.grpCur == 0);

  Run("null", "null", "[", "null", "empty", "1", "-test", "order", "0", "-filter", "]ungroup");
  assert(QSTACK.cur == 3 && QSTACK.grpCur == 0);

  Run("-discard", "-discard", "-discard");


  DeinitTest();
}
