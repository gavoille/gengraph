#include "../common.h"
#include <gengraph-cli/algos/tests.h>
#include <gengraph-cli/command/args.h>
#include <gengraph-cli/command/configs.h>


#define VERBOSE 0


void AddNecessaryObjects(command_config const * conf, size_t * tstackAllocLen, int indent)
{
  for (int i = 0; i < conf->nbParams; ++i) {
    command_param * param = &conf->params[i];
    if (param->type == CPARAM_TESTS) {
      for (int j = 0; j < param->nbQueries; ++j) {
        command_config const * subConf = &TESTS[randomu(NB_TESTS)];
        #if VERBOSE >= 1
          printf("%*s%s\n", indent, "", subConf->names[0]);
        #endif
        AddNecessaryObjects(subConf, tstackAllocLen, indent + 2);
        command_data C = CommandParamsAutoGen(*subConf);
        qtest_t * test = CommandData2Test(&C);
        ++TSTACK.len;
        if (TSTACK.len > *tstackAllocLen) {
          *tstackAllocLen = zmax(TSTACK.len, *tstackAllocLen * 3 / 2);
          REALLOC(TSTACK.tests, *tstackAllocLen);
        }
        TSTACK.tests[TSTACK.len - 1] = test;
      }
    } else if (param->type == CPARAM_QUERIES) {
      for (int j = 0; j < param->nbQueries; ++j) {
        Run("random", "6", ".3");
      }
    }
  }
}


int main(void)
{
  InitTest("TestConfig");
  // ChangeMainSeed(0ul);


  for (size_t i = 0; i < NB_TESTS; ++i) {
    command_config const * conf = &TESTS[i];
    #if VERBOSE >= 1
      printf("  TestConfig, testing %zu/%zu “%s”...\n", i, NB_TESTS, conf->names[0]);
    #endif

    Run("random", "6", ".3");
    size_t tstackAllocLen = 0;
    AddNecessaryObjects(conf, &tstackAllocLen, 4);

    command_data C = CommandParamsAutoGen(*conf);
    #if VERBOSE >= 2
      PrintCommandData(&C, 4);
    #endif
    qtest_t * test = CommandData2Test(&C);
    query * Q = GetLastQuery();
    bool testResult = test->fqtest(Q, test);
    (void)testResult;
    #if VERBOSE >= 1
      printf("    Result: %s\n", testResult ? "yes" : "no");
    #endif

    free_test(test);
    Run("-discard");
    assert(QSTACK.cur == -1);
  }

  free(TSTACK.tests);


  DeinitTest();
}
