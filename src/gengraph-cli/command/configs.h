#ifndef GENGRAPH_CLI_COMMAND_CONFIGS_H
#define GENGRAPH_CLI_COMMAND_CONFIGS_H


#include "command.h"


// Raccourcis de COMMAND_CONFIG pour une requête avec ses méthodes
#define QUERY_CONFIG(names, methods, ...) \
  COMMAND_CONFIG(names, CP_QUERY_METHODS(methods), __VA_ARGS__)
#define QUERY_CONFIG_NOT_READY(names, methods, ...) \
  COMMAND_CONFIG_NOT_READY(names, CP_QUERY_METHODS(methods), __VA_ARGS__)


// query.c
query * CommandData2Query(command_data * C);


// test.c
typedef struct {
  qtest_t * * tests;
  size_t len;
} tests_stack_t;

extern tests_stack_t TSTACK;

qtest_t * CommandData2Test(command_data * C);


// base_graphs.c
query * ParseAlkaneArgs(void);


// base_graphs.c, compound_graphs.c, ops.c
extern command_config const baseGraphConfs[], compoundGraphConfs[], opConfs[];
extern size_t const baseGraphConfsLen, compoundGraphConfsLen, opConfsLen;


#endif
