#ifndef GENGRAPH_CLI_QUERY_TEST_H
#define GENGRAPH_CLI_QUERY_TEST_H


#include "query_prop.h"


typedef bool fqtest_t(query * Q, void * data);

fqtest_t qtest_true, qtest_not, qtest_and, qtest_or, qtest_xor,
  qtest_random, qtest_init, qtest_store, qtest_prop, qtest_same_id,
  qtest_same, qtest_iso, qtest_minor, qtest_sub, qtest_isub, qtest_deg,
  qtest_forest, qtest_biconnected, qtest_ps1, qtest_tw2;


typedef struct {
  cstring name;
  fqtest_t * test;
  void * data;
  void (* free_data)(void * data);
} qtest_t;



#endif
