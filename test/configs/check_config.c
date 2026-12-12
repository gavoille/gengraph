#include "../common.h"
#include <gengraph-cli/algos/check.h>
#include <gengraph-cli/algos/check_print.h>
#include <gengraph-cli/command/args.h>
#include <gengraph-cli/command/configs.h>


#define VERBOSE 0


void AddNecessaryObjects(command_config const * conf)
{
  for (int i = 0; i < conf->nbParams; ++i) {
    command_param * param = &conf->params[i];
    if (param->type == CPARAM_QUERIES) {
      for (int j = 0; j < param->nbQueries; ++j) {
        Run("gabriel", "6", "-init");
      }
    }
  }
}


int main(int argc, char * argv[])
{
  (void)argc;
  InitTest("CheckConfig");
  // ChangeMainSeed(0ul);


  CHECK_OUT = hm_open_o_file(ChangeFilename(argv[0], "check.txt").s, true, false);

  for (size_t i = 0; i < NB_CHECKS; ++i) {
    command_config const * conf = &CHECKS[i];
    if (conf->nbNames <= 0) {
      continue;
    }
    #if VERBOSE >= 1
      printf("  CheckConfig, testing %zu/%zu “%s”... ", i, NB_CHECKS, conf->names[0]);
    #endif

    for (int j = 0; j < (i == CHECK_RS ? 5 : 2); ++j) {
      #if VERBOSE >= 1
        printf("%d ", j);
      #endif

      AddNecessaryObjects(conf);

      command_data C = CommandParamsAutoGen(*conf);
      #if VERBOSE >= 2
        printf("\n");
        PrintCommandData(&C, 4);
      #endif
      CommandData2Check(&C);

      ARGS.argc = 1; // pour PrintInvocationCmd()
      ARGS.argv = (char const *[]){ argv[0] };
      Check();

      assert(QSTACK.cur == -1);
    }
    #if VERBOSE >= 1
      printf("OK\n");
    #endif
  }

  hm_o_close(CHECK_OUT);


  DeinitTest();
}
