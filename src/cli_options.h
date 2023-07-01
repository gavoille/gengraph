#ifndef GENGRAPH_CLI_OPTIONS_H
#define GENGRAPH_CLI_OPTIONS_H


#include "cli.h"
#include "query.h"

#include <fcntl.h>


#define Q_STACK_LEN 32

#define CASE_ARG(str) \
  else if (streq(CLI.curArg, str))
#define CASE_ARG_IN(...) \
  else if (strIsAmong(CLI.curArg, ARRAY_SIZE((char const *[]){ __VA_ARGS__ }), (char const *[]){ __VA_ARGS__ }))

#define SAME_AS_NEXT(name) { #name }


bool strIsAmong(cstring str, int listLen, cstring strList[]);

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
