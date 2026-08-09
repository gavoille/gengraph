#ifndef GENGRAPH_CLI_COMMAND_QUERY_H
#define GENGRAPH_CLI_COMMAND_QUERY_H


#include "command.h"


// Raccourcis de COMMAND_CONFIG pour une requête avec ses méthodes
#define QUERY_CONFIG(names, methods, ...) \
  COMMAND_CONFIG(names, CP_QUERY_METHODS(methods), __VA_ARGS__)
#define QUERY_CONFIG_NOT_READY(names, methods, ...) \
  COMMAND_CONFIG_NOT_READY(names, CP_QUERY_METHODS(methods), __VA_ARGS__)


query * CommandData2Query(command_data * C);


// base_graphs.c
query * ParseAlkaneArgs(void);


extern command_config const baseGraphConfs[], compoundGraphConfs[], opConfs[];
extern size_t const baseGraphConfsLen, compoundGraphConfsLen, opConfsLen;


#endif
