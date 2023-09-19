#ifndef GENGRAPH_CLI_ARGS_H
#define GENGRAPH_CLI_ARGS_H


#include "common.h"
#include "settings.h"
#include "query_test.h"
#include "help.h"


// Teste le paramètre actuel sur une ou plusieurs chaines de caractères
#define CASE_ARG(str) \
  else if (streq(ARGS.curArg, str))
#define CASE_ARG_IN(...) \
  else if (StrPosIn(ARGS.curArg, { __VA_ARGS__ }) >= 0)

// Quelques explications sur les macros et structures utilisées sont données dans cli_graphs.c
#define HEAD_ARG(head, ...) head
#define TAIL_ARGS(head, ...) __VA_ARGS__


typedef struct {
  int argc; // accès global à argc et argv
  cstring const * argv;
  cstring curArg; // argument en cours de traitement
  int argi; // indice de l'argument en cours

  int argsStackLen, argsStack[5]; // indices des paramètres désignant la section de l'aide en cours de traitement (CheckHelp())

  int lastInstrPos; // position du début de l'intruction précédente
  int labelsPos[32]; // positions des étiquettes dans argv, pour -n-times
} args_data;

extern args_data ARGS;


inline void CheckProba(double p)
/* Vérifie que p est bien une probabilité. */
{ if (p < 0. || p > 1.) FatalError(GGERR_INVALID_PROBA); }

void ParseArgs(int begin, int end);

// args_graphs.c
query * ParseGraphArgs(void);

// args_misc.c
bool ParseMiscOptions(void);
bool ParseQueryMiscOptions(query * Q);
bool ParseStackOptions(void);

// args_output.c
bool ParseOutputSettingsOptions(void);
void ExecQueriesGroup(void * arg);
void GuessFormat(cstring filename);
bool ParseOutputOptions(void);

// args_check.c
void ParseCheckArgs(void);
query * ExecCheckAndGetGraph(query * Q);

// args_test.c
inline bool CallCurTest(query * Q)
{
  qtest_t * test = &SETT.tests[SETT.curTest];
  return test->test(Q, test->data);
}
void ParseTestArgs(void);
cmd_string GetTestName(qtest_t test);

// args_xy.c
void ParseXYArgs(void);


#endif
