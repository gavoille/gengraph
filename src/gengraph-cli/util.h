#ifndef GENGRAPH_CLI_UTIL_H
#define GENGRAPH_CLI_UTIL_H


#include "common.h"


void PrintInvocationCmd(HM_OStream * stream);

int OpenPathWithSystem(char const * dflEnvName, char const * path);


char const * TopChrono(int i);


void InitMainSeed(void);

void InitQueryRNGs(query * Q);
void InitQuerySeeds(query * Q);


typedef struct {
  int sepIndex, firstQ, nbQ; // indice du séparateur ouvrant, indice de la première requête dans la pile, nombre de requêtes
} group_info;

bool HasClosedGroupAtEnd(void);
group_info GetCurrentGroupInfo(bool forGraph);


#endif
