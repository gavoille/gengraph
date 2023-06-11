#ifndef GENGRAPH_CLI_OPTIONS_H
#define GENGRAPH_CLI_OPTIONS_H


#include "cli.h"
#include "query.h"

#include <fcntl.h>


#define Q_STACK_LEN 32

#define CASE_ARG(str) \
  else if (streq(CLI.curArg, str))
#define CASE_ARG_2(str1, str2) \
  else if (streq(CLI.curArg, str1) || streq(CLI.curArg, str2))

#define SAME_AS_NEXT(name) { #name }


bool ParseMiscOptions();
bool ParseQueryMiscOptions(query * Q);
bool ParseStackOptions(query * Qstack[], int * Qcur);

// cli_xy.c
void ParseXYArgs(void);

// cli_filters.c
void ParseFilterArgs(void);

// cli_check.c
void ParseCheckArgs(void);

// cli_graphs.c
query * ParseGraphArgs(void);


#endif
