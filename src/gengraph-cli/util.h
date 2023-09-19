#ifndef GENGRAPH_CLI_UTIL_H
#define GENGRAPH_CLI_UTIL_H


#include "common.h"


cmd_string GetInvocationCmd(void);

cstring TopChrono(int i);

inline void Ruling(cstring s, int n)
{
  for (int i = 0; i < n; ++i) {
    printf("%s", s);
  }
}
inline void Bar(void) // barre de séparation
{ Ruling("―", 80); printf("\n"); }

cstring FormatInt(long i);


#endif
