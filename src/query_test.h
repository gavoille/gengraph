#ifndef GENGRAPH_QUERY_TEST_H
#define GENGRAPH_QUERY_TEST_H


#include "query_prop.h"


typedef struct {
  cstring name;
  bool (* test)(query * Q, void * data);
  void * data;
  void (* free_data)(void * data);
} query_test_t;


#endif
