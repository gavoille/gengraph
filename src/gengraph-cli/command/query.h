#ifndef GENGRAPH_CLI_COMMAND_QUERY_H
#define GENGRAPH_CLI_COMMAND_QUERY_H


#include "command_config.h"


query * CommandData2Query(command_data * C);

query * ParseGraphArgs(void);
query * ParseOperationArgs(void);


// base_graphs.c
query * ParseAlkaneArgs(void);


extern command_config baseGraphConfs[], compoundGraphConfs[], opConfs[];
extern size_t baseGraphConfsLen, compoundGraphConfsLen, opConfsLen;


#endif
