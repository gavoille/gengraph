#ifndef GENGRAPH_CLI_COMMAND_ARGS_H
#define GENGRAPH_CLI_COMMAND_ARGS_H


#include "../common.h"


// base_graphs.c, compound_graphs.c, ops.c
query * ParseGraphArgs(void);
query * ParseOperationArgs(void);


// check.c
void ParseCheckArgs(void);


// test.c
typedef struct qtest_t qtest_t;

void free_test(qtest_t * test);
int GetPropIndex(char const * propName, bool mustHaveProp);
qtest_t * ParseTestArgs(bool required);
fixed_str GetTestName(qtest_t * test);


// xy.c
void ParseXYArgs(void);
void ParseXYPreArgs(void);
void ParseXYPostArgs(void);


#endif
