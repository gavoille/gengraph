#ifndef GENGRAPH_CLI_ARGS_H
#define GENGRAPH_CLI_ARGS_H


#include "query_test.h"
#include "help.h"


// Teste le paramètre actuel sur une ou plusieurs chaines de caractères
#define ARG_EQ(str) (strcmp(ARGS.cur, str) == 0)
#define ARG_IN(...) \
  ((ARGS.caseI = index_of_str(ARGS.cur, { __VA_ARGS__ })) >= 0)


typedef struct {
  int argc; // accès global à argc et argv
  cstring const * argv;
  cstring cur; // argument en cours (raccourci pour argv[argi])
  int argi, caseI; // indices de l'argument en cours et du cas trouvé avec ARG_IN()

  int stackLen, stack[5]; // indices des paramètres désignant la section de l'aide en cours de traitement (CheckHelp())

  int nbBlockOpen, blockOpen[STACK_LEN]; // positions des ouvertures de blocs dans argv
} args_data;

extern args_data ARGS;


inline void CheckProba(double p)
/* Vérifie que p est bien une probabilité. */
{ if (p < 0. || p > 1.) FatalError(GGERR_INVALID_PROBA, GetCurInstrStr().s); }

void RemoveGroupsAfterStack(void);
void ParseArgs(int begin, int end);

// args_graphs.c
int * GetUserInts(int * userInts, size_t * len, char const * userName);
query * ParseGraphArgs(void);
query * ParseOperationArgs(void);

// args_misc.c
bool ParseControlFlowOptions(int firstBlockOpen,
  void (* parseFct)(int begin, int end, void * data), void * data);
bool ParseMiscOptions(void);
bool ParseAlgoOptions(void);
void InitializedIsError(query * Q, bool onlyMultiRefs);
bool ParseQueryOptions(query * Q);
void EnsureSpaceInQStack(int nbNewQ);
bool ParseStackOptions(void);
bool ParseGroupOptions(void);

// args_output.c
bool ParseOutputSettingsOptions(void);
bool ParseOutputOptions(void);

// args_check.c
void ParseCheckArgs(void);
query * ExecCheckAndGetGraph(query * Q);

// args_test.c
int GetPropIndex(char const * propName, bool mustBeProp);
void free_test(qtest_t test);
qtest_t ParseTestArgs(void);
fixed_str GetTestName(qtest_t test);

// args_xy.c
void ParseXYArgs(query * Q);


#endif
