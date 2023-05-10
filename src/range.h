#ifndef GENGRAPH_RANGE_H
#define GENGRAPH_RANGE_H


#include "common.h"


enum{
  R_EQ,   // code =x
  R_INF,  // code <x
  R_SUP,  // code >x
  R_INT,  // code x-y
  R_TRUE  // code t
};


int ReadRange(cstring s, int *R);

int InRange(int const x, const int* const R);


#endif
