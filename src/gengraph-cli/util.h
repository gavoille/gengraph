#ifndef GENGRAPH_CLI_UTIL_H
#define GENGRAPH_CLI_UTIL_H


#include "common.h"


void PrintInvocationCmd(HM_OutputStream * stream);

bool OpenPathWithSystem(char const * dflEnvName, char const * path);


char const * TopChrono(int i);


inline void Ruling(char const * s, int n)
{
  for (int i = 0; i < n; ++i) {
    printf("%s", s);
  }
}

inline void Bar(void) // barre de séparation
{ Ruling("―", 80); printf("\n"); }


void InitMainSeed(void);

void InitQuerySubSeeds(query * Q);
void InitQuerySeeds(query * Q);


typedef struct {
  int sepIndex, firstQ, nbQ; // indice du séparateur ouvrant, indice de la première requête dans la pile, nombre de requêtes
} group_info;

bool HasClosedGroupAtEnd(void);
group_info GetCurrentGroupInfo(bool forGraph);


#endif
