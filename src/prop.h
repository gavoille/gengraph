#ifndef GENGRAPH_PROP_H
#define GENGRAPH_PROP_H


#include "common.h"


typedef struct query query;


typedef struct {
  cstring name;
  int (* generator)(query * Q);
} prop_t;

extern prop_t const PROPS[];


#endif
