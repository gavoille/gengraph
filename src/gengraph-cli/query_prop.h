#ifndef GENGRAPH_CLI_QUERY_PROP_H
#define GENGRAPH_CLI_QUERY_PROP_H


#include "common.h"


typedef struct {
  cstring name;
  int (* prop)(query * Q);
} qprop_t;

extern qprop_t const QPROPS[];


#endif
