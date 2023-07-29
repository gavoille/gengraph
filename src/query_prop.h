#ifndef GENGRAPH_QUERY_PROP_H
#define GENGRAPH_QUERY_PROP_H


#include "common.h"


typedef struct query query;


typedef struct {
  cstring name;
  int (* prop)(query * Q);
} query_prop_t;

extern query_prop_t const QPROPS[];


#endif
