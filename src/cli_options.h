#ifndef GENGRAPH_CLI_OPTIONS_H
#define GENGRAPH_CLI_OPTIONS_H


#include "cli.h"
#include "query.h"

#include <fcntl.h>


// Teste le paramètre actuel sur une ou plusieurs chaines de caractères
#define CASE_ARG(str) \
  else if (streq(CLI.curArg, str))
#define CASE_ARG_IN(...) \
  else if (strIsAmong(CLI.curArg, ARRAY_SIZE((cstring[]){ __VA_ARGS__ }), (cstring[]){ __VA_ARGS__ }))

// Quelques explications sur les macros et structures utilisées sont données dans cli_graphs.c
#define HEAD_ARG(head, ...) head
#define TAIL_ARGS(head, ...) __VA_ARGS__


typedef struct {
  query * stack[Q_STACK_LEN]; // pile des graphes (ou des requêtes de graphes)
  int cur; // numéro de l'élément actuel
} cli_queries_data;

extern cli_queries_data CLI_Q;


bool strIsAmong(cstring str, int listLen, cstring strList[]);

inline void CheckProba(double p)
/* Vérifie que p est bien une probabilité. */
{ if (p < 0. || p > 1.) FatalError(GGERR_INVALID_PROBA); }

bool ParseMiscOptions(void);
bool ParseQueryMiscOptions(query * Q);
bool ParseStackOptions(void);

// cli_xy.c
void ParseXYArgs(void);

// cli_filters.c
void ParseFilterArgs(void);

// cli_check.c
void ParseCheckArgs(query * Q);

// cli_graphs.c
query * ParseGraphArgs(void);


#endif
