#ifndef GENGRAPH_CLI_UTIL_H
#define GENGRAPH_CLI_UTIL_H


#include "common.h"


void PrintInvocationCmd(HM_OStream * stream);

int OpenPathWithSystem(char const * dflEnvName, char const * path);


char const * TopChrono(int i);


inline void Ruling(HM_OStream * out, char const * s, int n)
{
  for (int i = 0; i < n; ++i) {
    hm_printf(out, "%s", s);
  }
}

inline void Bar(HM_OStream * out) // barre de séparation
{ Ruling(out, "―", 80); hm_printf(out, "\n"); }


void InitMainSeed(void);

void InitQueryRNGs(query * Q);
void InitQuerySeeds(query * Q);


typedef struct {
  int sepIndex, firstQ, nbQ; // indice du séparateur ouvrant, indice de la première requête dans la pile, nombre de requêtes
} group_info;

bool HasClosedGroupAtEnd(void);
group_info GetCurrentGroupInfo(bool forGraph);


#endif
