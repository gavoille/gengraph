#ifndef GENGRAPH_CLI_COMMAND_CONFIGS_H
#define GENGRAPH_CLI_COMMAND_CONFIGS_H


#include "command.h"


// Raccourci de COMMAND_CONFIG pour une requête avec ses méthodes
#define QUERY_CONFIG(names, methods, ...) \
  COMMAND_CONFIG(names, CP_QUERY_METHODS(methods), __VA_ARGS__)


// query.c
query * CommandData2Query(command_data * C, bool inheritedSeed);

// base_graphs.c
query * ParseAlkaneArgs(void);

// base_graphs.c, compound_graphs.c, ops.c
extern command_config const BASE_GRAPHS[], COMPOUND_GRAPHS[], OPS[];
extern size_t const NB_BASE_GRAPHS, NB_COMPOUND_GRAPHS, NB_OPS;


// check.c
void CommandData2Check(command_data * C);

extern command_config const CHECKS[];
extern size_t const NB_CHECKS;


// test.c
typedef struct {
  qtest_t * * tests;
  size_t len;
} tests_stack_t;

extern tests_stack_t TSTACK;

qtest_t * CommandData2Test(command_data * C);

extern command_config const TESTS[];
extern size_t const NB_TESTS;


// xy.c
void CommandData2XY(command_data * C, query_xy_command * xyCmd);

extern command_config const XY_CONFS[], XY_PRE[], XY_POST[];
extern size_t const NB_XY_CONFS, NB_XY_PRE, NB_XY_POST;


#endif
