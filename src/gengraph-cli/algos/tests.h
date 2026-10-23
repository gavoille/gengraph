#ifndef GENGRAPH_CLI_ALGOS_TESTS_H
#define GENGRAPH_CLI_ALGOS_TESTS_H


#include "props.h"
#include <gengraph/graph.h>
#include <gengraph/syntax/selectors.h>


typedef struct qtest_t qtest_t;

typedef bool fqtest_t(query * Q, qtest_t * test);

// Les fonctions exécutant un test
fqtest_t qtest_true, qtest_not, qtest_and, qtest_or, qtest_xor,
  qtest_random, qtest_init, qtest_store, qtest_prop, qtest_same_id,
  qtest_same, qtest_iso, qtest_minor, qtest_sub, qtest_isub, qtest_deg,
  qtest_forest, qtest_biconnected, qtest_chordal, qtest_eulerian,
  qtest_ps1, qtest_tw2;


struct qtest_t {
  char const * name;
  fqtest_t * fqtest;
  struct {
    int * i;
    double * d;
    query * Q;
    intsel_t * sel;
    qprop_t const * prop;
    qtest_t * * t; size_t tLen;
  } param;
};


#endif
