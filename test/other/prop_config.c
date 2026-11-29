#include "../common.h"
#include <gengraph-cli/algos/props.h>


#define VERBOSE 0


int main(void)
{
  InitTest("PropConfig");
  // ChangeMainSeed(0ul);


  for (size_t i = 0; i < NB_QPROPS; ++i) {
    qprop_t const * prop = &QPROPS[i];
    #if VERBOSE >= 1
      printf("  PropConfig, testing %zu/%zu “%s”...\n", i, NB_QPROPS, prop->name);
    #endif

    Run("random", "8", ".2");

    query * Q = GetLastQuery();
    int propResult = prop->prop(Q);
    (void)propResult;
    #if VERBOSE >= 1
      printf("    Result: %d\n", propResult);
    #endif

    Run("-discard");
    assert(QSTACK.cur == -1);
  }


  DeinitTest();
}
