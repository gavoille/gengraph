#include "../common.h"
#include <gengraph-cli/command/configs.h>


#define VERBOSE 0


int main(void)
{
  InitTest("XYConfig");
  // ChangeMainSeed(0ul);


  Run("random", "15", ".3", "-xy", "unif", "cycle", "15", "-xy", "cycle", "-op", "union");

  for (size_t i = 0; i < NB_XY_CONFS; ++i) {
    command_config const * conf = &XY_CONFS[i];
    #if VERBOSE >= 1
      printf("  XYConfig, testing %zu/%zu “%s”...\n", i, NB_XY_CONFS, conf->names[0]);
    #endif

    Run("-dup");
    if (conf->params[0].mode == XY_TREE) {
      Run("-dup", "-init");
    }

    command_data C = CommandParamsAutoGen(*conf);
    #if VERBOSE >= 2
      PrintCommandData(&C, 4);
    #endif
    query_xy_command xyCmd;
    CommandData2XY(&C, &xyCmd);
    query * Q = GetLastQuery();
    Q->xy = new_query_xy();
    Q->xy->xyMain = xyCmd;

    if (conf->params[0].mode != XY_LOAD) {
      int nbBefore = RANDbit(),
        nbAfter = randomu(4);
      for (int j = 0; j < nbBefore; ++j) {
        command_config const * adjConf = &XY_ADJ_BEFORE[randomu(NB_XY_ADJ_BEFORE)];
        C = CommandParamsAutoGen(*adjConf);
        CommandData2XY(&C, &xyCmd);
        dynarr_push(&Q->xy->xyBefore, xyCmd);
      }
      for (int j = 0; j < nbAfter; ++j) {
        command_config const * adjConf = &XY_ADJ_AFTER[randomu(NB_XY_ADJ_AFTER)];
        C = CommandParamsAutoGen(*adjConf);
        CommandData2XY(&C, &xyCmd);
        dynarr_push(&Q->xy->xyAfter, xyCmd);
      }
    }

    QueryInit(Q);
    assert(Q->xy->pos != NULL);

    Run("-discard");
    assert(QSTACK.cur == 0);
  }

  Run("-discard");


  DeinitTest();
}
