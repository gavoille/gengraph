#ifndef GENGRAPH_CLI_ARGS_H
#define GENGRAPH_CLI_ARGS_H


#include "common.h"
#include "settings.h"
#include "query_test.h"
#include "help.h"


// Teste le paramètre actuel sur une ou plusieurs chaines de caractères
#define CASE_ARG(str) \
  else if (strcmp(ARGS.cur, str) == 0)
#define CASE_ARG_IN(...) \
  else if ((ARGS.caseI = StrPosIn(ARGS.cur, { __VA_ARGS__ })) >= 0)


typedef struct {
  int argc; // accès global à argc et argv
  cstring const * argv;
  cstring cur; // argument en cours (raccourci pour argv[argi])
  int argi, caseI; // indices de l'argument en cours et du cas trouvé avec CASE_ARG_IN()

  int stackLen, stack[5]; // indices des paramètres désignant la section de l'aide en cours de traitement (CheckHelp())

  int lastInstrPos; // position du début de l'intruction précédente
  int labelsPos[32]; // positions des étiquettes dans argv, pour les boucles
} args_data;

extern args_data ARGS;


inline void CheckProba(double p)
/* Vérifie que p est bien une probabilité. */
{ if (p < 0. || p > 1.) FatalError(GGERR_INVALID_PROBA, GetCurInstrStr().s); }

void ParseArgs(int begin, int end);

// args_graphs.c
void InitSeeds(query * Q);
query * ParseGraphArgs(void);
query * ParseOperationArgs(void);

// args_misc.c
bool ParseMiscOptions(void);
bool ParseQueryMiscOptions(query * Q);
bool ParseStackOptions(void);
bool ParseGroupOptions(void);

// args_output.c
bool ParseOutputSettingsOptions(void);
void FreeLastQuery(void);
bool ParseOutputOptions(void);
bool ParseOutputGroupOptions(void);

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
void ParseXYArgs(query * Q);


#endif
