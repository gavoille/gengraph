#ifndef GENGRAPH_CLI_ALGOS_PROPS_H
#define GENGRAPH_CLI_ALGOS_PROPS_H


#include "../common.h"


typedef struct qprop_t {
  char const * name;
  int (* prop)(query * Q);
} qprop_t;

extern qprop_t const QPROPS[];
extern size_t const NB_QPROPS;


#endif
