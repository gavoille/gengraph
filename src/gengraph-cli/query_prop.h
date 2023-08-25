#ifndef GENGRAPH_QUERY_PROP_H
#define GENGRAPH_QUERY_PROP_H


#include <gengraph/common.h>


typedef struct query query;


typedef struct {
  cstring name;
  int (* prop)(query * Q);
} qprop_t;

extern qprop_t const QPROPS[];


#endif
