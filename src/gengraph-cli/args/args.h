#ifndef GENGRAPH_CLI_ARGS_ARGS_H
#define GENGRAPH_CLI_ARGS_ARGS_H


#include "../algos/props.h"
#include "../help.h"

#include <setjmp.h>


// Teste le paramètre actuel sur une ou plusieurs chaines de caractères
#define ARG_EQ(str) (strcmp(ARGS.cur, str) == 0)
#define ARG_IN(...) \
  ((ARGS.caseI = index_of_str(ARGS.cur, { __VA_ARGS__ })) >= 0)


typedef struct {
  int argc; // accès global à argc et argv
  char const * const * argv;
  char const * cur; // argument en cours (raccourci pour argv[argi])
  int argi, caseI; // indices de l'argument en cours et du cas trouvé avec ARG_IN()

  int stackLen, stack[5]; // indices des paramètres désignant la section de l'aide en cours de traitement (CheckHelp())

  int nbBlockOpen, blockOpen[STACK_LEN]; // positions des ouvertures de blocs dans argv

  jmp_buf backToParsing; // pour revenir à la suite de l'analyse des arguments
  bool stop; // pour arrêter un shell ou un script
} args_data;

extern args_data ARGS;

typedef struct query_xy query_xy;

extern query_xy * default_xy;


void RemoveGroupsAfterStack(void);
void ParseArgs(int begin, int end);


// misc.c
query * GetLastQuery(void);
void InitializedIsError(query * Q, bool orSingleRef);
query * GetLastQNonInit(bool orSingleRef);
bool ParseControlFlowOptions(int firstBlockOpen, void (* parseFct)(int begin, int end, void * data), void * data);
bool ParseMiscOptions(void);
void PrintProp(qprop_t prop);
bool ParseAlgoOptions(void);
bool ParseQueryOptions(void);


// stack.c
void EnsureSpaceInQStack(int nbNewQ);
bool ParseStackOptions(void);
bool ParseGroupOptions(void);


// output.c
bool ParseOutputSettingsOptions(void);
bool ParseOutputOptions(void);


// shell.c
void LoadReadlineHistory(void);
char * ReadlineCompletionGenerator(char const * text, int state);
bool ParseShellOptions(void);


#endif
