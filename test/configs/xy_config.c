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
    if (conf->nbNames <= 0) {
      continue;
    }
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
    Q->xy = new_query_xy(Q);
    Q->xy->xyMain = xyCmd;

    int nbPre = randomu(3),
      nbPost = randomu(4);
    for (int j = 0; j < nbPre; ++j) {
      command_config const * preConf = &XY_PRE[randomu(NB_XY_PRE)];
      #if VERBOSE >= 1
        printf("    pre: %s\n", preConf->names[0]);
      #endif
      C = CommandParamsAutoGen(*preConf);
      CommandData2XY(&C, &xyCmd);
      #if VERBOSE >= 2
        PrintCommandData(&C, 6);
      #endif
      dynarr_push(&Q->xy->xyPre, xyCmd);
    }
    for (int j = 0; j < nbPost; ++j) {
      command_config const * postConf = &XY_POST[randomu(NB_XY_POST)];
      #if VERBOSE >= 1
        printf("    post: %s\n", postConf->names[0]);
      #endif
      C = CommandParamsAutoGen(*postConf);
      CommandData2XY(&C, &xyCmd);
      #if VERBOSE >= 2
        PrintCommandData(&C, 6);
      #endif
      dynarr_push(&Q->xy->xyPost, xyCmd);
    }

    QueryInit(Q);
    assert(Q->xy->pos != NULL);

    Run("-discard");
    assert(QSTACK.cur == 0);
  }

  Run("-discard");


  DeinitTest();
}
