#ifndef GENGRAPH_CLI_OPTIONS_H
#define GENGRAPH_CLI_OPTIONS_H


#include "cli.h"
#include "settings.h"
#include "util.h"
#include "query.h"
#include "query_test.h"


// Teste le paramètre actuel sur une ou plusieurs chaines de caractères
#define CASE_ARG(str) \
  else if (streq(CLI.curArg, str))
#define CASE_ARG_IN(...) \
  else if (StrPosIn(CLI.curArg, { __VA_ARGS__ }) >= 0)

// Quelques explications sur les macros et structures utilisées sont données dans cli_graphs.c
#define HEAD_ARG(head, ...) head
#define TAIL_ARGS(head, ...) __VA_ARGS__


typedef struct {
  int argc; // accès global à argc et argv
  cstring const * argv;

  int argsStackLen, argsStack[5]; // indices des paramètres désignant la section de l'aide en cours de traitement (CheckHelp())
  int curArgNum; // paramètre en cours de traitement
  cstring curArg;

  int lastInstrPos; // position de la dernière instruction
  int labelsPos[32]; // positions des étiquettes dans argv, pour -n-times

  query * Qstack[Q_STACK_LEN]; // pile des graphes (ou des requêtes de graphes)
  int Qcur; // numéro de l'élément actuel
} cli_data;

extern cli_data CLI;


inline void CheckProba(double p)
/* Vérifie que p est bien une probabilité. */
{ if (p < 0. || p > 1.) FatalError(GGERR_INVALID_PROBA); }

bool ParseMiscOptions(void);
bool ParseQueryMiscOptions(query * Q);
bool ParseStackOptions(void);

// main.c
void ParseArgs(int begin, int end);

// cli_output.c
bool ParseOutputSettingsOptions(void);
void ExecQueriesGroup(void * arg);
void GuessFormat(cstring filename);
bool ParseOutputOptions(void);

// cli_check.c
void ParseCheckArgs(void);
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
