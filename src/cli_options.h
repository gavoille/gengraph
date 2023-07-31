#ifndef GENGRAPH_CLI_OPTIONS_H
#define GENGRAPH_CLI_OPTIONS_H


#include "cli.h"
#include "util.h"
#include "settings.h"
#include "query.h"
#include "query_test.h"

#include <fcntl.h>


// Teste le paramètre actuel sur une ou plusieurs chaines de caractères
#define CASE_ARG(str) \
  else if (streq(CLI.curArg, str))
#define CASE_ARG_IN(...) \
  else if (str_pos_in(CLI.curArg, { __VA_ARGS__ }) >= 0)

// Quelques explications sur les macros et structures utilisées sont données dans cli_graphs.c
#define HEAD_ARG(head, ...) head
#define TAIL_ARGS(head, ...) __VA_ARGS__


typedef struct {
  query * stack[Q_STACK_LEN]; // pile des graphes (ou des requêtes de graphes)
  int cur; // numéro de l'élément actuel
} cli_queries_data;

extern cli_queries_data CLI_Q;


inline void CheckProba(double p)
/* Vérifie que p est bien une probabilité. */
{ if (p < 0. || p > 1.) FatalError(GGERR_INVALID_PROBA); }

bool ParseMiscOptions(void);
bool ParseQueryMiscOptions(query * Q);
bool ParseStackOptions(void);

void ExecQueriesGroup(void * arg);

// main.c
void ParseArgs(int begin, int end);

// cli_check.c
void ParseCheckArgs(query * Q);
query * ExecCheckAndGetGraph(query * Q);

// cli_graphs.c
query * ParseGraphArgs(void);

// cli_test.c
inline bool CallCurTest(query * Q)
{
  qtest_t * test = &SETT.tests[SETT.curTest];
  return test->test(Q, test->data);
}
void ParseTestArgs(void);
cmd_string GetTestName(qtest_t test);

// cli_xy.c
void ParseXYArgs(void);


#endif
