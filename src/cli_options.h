#ifndef GENGRAPH_CLI_OPTIONS_H
#define GENGRAPH_CLI_OPTIONS_H


#include "cli.h"
#include "query.h"

#include <fcntl.h>


#define Q_STACK_LEN 256

#define CASE_ARG(str) \
  else if (streq(CLI.curArg, str))
#define CASE_ARG_IN(...) \
  else if (strIsAmong(CLI.curArg, ARRAY_SIZE((char const *[]){ __VA_ARGS__ }), (char const *[]){ __VA_ARGS__ }))

// Quelques explications sur les macros et structures utilisées sont données dans cli_graphs.c
#define HEAD_ARG(head, ...) head
#define TAIL_ARGS(head, ...) __VA_ARGS__


bool strIsAmong(cstring str, int listLen, cstring strList[]);

inline void CheckProba(double p)
/* Vérifie que p est bien une probabilité. */
{ if (p < 0. || p > 1.) FatalError(GGERR_INVALID_PROBA); }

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
