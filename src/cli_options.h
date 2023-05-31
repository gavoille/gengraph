#ifndef GENGRAPH_CLI_OPTIONS_H
#define GENGRAPH_CLI_OPTIONS_H


#include "cli.h"
#include "query.h"


#define SAME_AS_NEXT(name) { #name }


bool ParseMiscOptions();
bool ParseQueryMiscOptions(query * Q);

// cli_xy.c
void ParseXYArgs(void);

// cli_filters.c
void ParseFilterArgs(void);

// cli_check.c
void ParseCheckArgs(void);

// cli_graphs.c
query * ParseGraphArgs(void);


#endif
