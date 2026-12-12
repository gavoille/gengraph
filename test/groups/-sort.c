#include "../common.h"


int main(void)
{
  InitTest("-sort");
  // ChangeMainSeed(0ul);


  Run("empty", "5", "empty", "4", "empty", "7", "empty", "2", "empty", "9", "empty", "6", "empty", "5", "-sort", "order");
  assert(QSTACK.cur == 6);

  int const values[] = { 2, 4, 5, 5, 6, 7, 9 };
  for (size_t i = 0; i < array_len(values); ++i) {
    assert(QSTACK.stack[i]->n == values[i]);
  }

  ClearStacks();


  Run("empty", "5", "empty", "4", "empty", "7", "empty", "2", "empty", "9", "empty", "6", "empty", "5", "-sort-inv", "order");
  assert(QSTACK.cur == 6);

  for (size_t i = 0; i < array_len(values); ++i) {
    assert(QSTACK.stack[i]->n == values[array_len(values) - 1 - i]);
  }

  ClearStacks();


  DeinitTest();
}
