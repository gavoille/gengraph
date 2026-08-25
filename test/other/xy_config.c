#include "../common.h"
#include <gengraph-cli/command/configs.h>


int main(void)
{
  InitTest("XYConfig");
  // ChangeMainSeed(0ul);


  Run("random", "15", ".3", "cycle", "15", "-xy", "cycle", "-op", "union");

  for (size_t i = 0; i < NB_XY_CONFS; ++i) {
    command_config const * conf = &XY_CONFS[i];
    Run("-dup");
    if (conf->params[0].mode == XY_TREE) {
      Run("-dup");
    }

    command_data C = CommandParamsAutoGen(*conf);
    query_xy_command xyCmd;
    CommandData2XY(&C, &xyCmd);
    query * Q = GetLastQuery();
    Q->xy = new_query_xy();
    Q->xy->xyMain = xyCmd;

    int nbBefore = RANDbit(),
      nbAfter = randomu(4);
    for (int j = 0; j < nbBefore; ++j) {
      C = CommandParamsAutoGen(XY_ADJ_BEFORE[randomu(NB_XY_ADJ_BEFORE)]);
      CommandData2XY(&C, &xyCmd);
      dynarr_push(&Q->xy->xyBefore, xyCmd);
    }
    for (int j = 0; j < nbAfter; ++j) {
      C = CommandParamsAutoGen(XY_ADJ_AFTER[randomu(NB_XY_ADJ_AFTER)]);
      CommandData2XY(&C, &xyCmd);
      dynarr_push(&Q->xy->xyAfter, xyCmd);
    }

    QueryInit(Q);
    assert(Q->xy->pos != NULL);

    Run("-discard");
    assert(QSTACK.cur == 0);
  }

  Run("-discard");


  DeinitTest();
}
