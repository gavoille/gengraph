#include "query_test.h"
#include <gengraph/util/misc.h>
#include <gengraph/util/sort.h>
#include <gengraph/algos/algos.h>
#include <gengraph/conv.h>
#include <gengraph/algos/path.h>
#include <gengraph/query.h>
#include <gengraph/algos/exploration.h>
#include <gengraph-formats/selectors.h>


typedef struct graph_pair {
  graph * G1, * G2;
} graph_pair_t;

static graph_pair_t GetGraphPair(query * Q, void * data)
/* Renvoie le couple de graphes pour un test entre deux graphes. */
{
  MakeQueryStored(Q);
  struct {
    graph * G; // le graphe absorbé par le test
    bool has; // si la variante has-* a été invoquée plutôt que is-*
  } * testData = data;
  return testData->has ? (graph_pair_t){ testData->G, Q->G } : (graph_pair_t){ Q->G, testData->G };
}


bool qtest_true(query * Q, void * data)
{ return true; }


bool qtest_not(query * Q, void * data)
{
  qtest_t * subTest = *(qtest_t * *)data;
  return !subTest->test(Q, subTest->data);
}


bool qtest_and(query * Q, void * data)
{
  qtest_t * tests = *(qtest_t * *)data;
  return tests[0].test(Q, tests[0].data) && tests[1].test(Q, tests[1].data);
}


bool qtest_or(query * Q, void * data)
{
  qtest_t * tests = *(qtest_t * *)data;
  return tests[0].test(Q, tests[0].data) || tests[1].test(Q, tests[1].data);
}


bool qtest_xor(query * Q, void * data)
{
  qtest_t * tests = *(qtest_t * *)data;
  return tests[0].test(Q, tests[0].data) != tests[1].test(Q, tests[1].data);
}


bool qtest_random(query * Q, void * data)
{ return RAND() <= *(long *)data; }


bool qtest_prop(query * Q, void * data)
{
  struct {
    qprop_t prop;
    intsel_t * sel;
  } * testData = data;
  return IntSelMatch(testData->sel, testData->prop.prop(Q));
}


bool qtest_same_id(query * Q, void * data)
{
  struct {
    int nbIds;
    int ids[];
  } * testData = data;
  return BSEARCH(&Q->id, testData->ids, testData->nbIds, fcmp_int) != NULL;
}


bool qtest_iso(query * Q, void * data)
{
  graph_pair_t G = GetGraphPair(Q, data);
  int * T = Isomorphism(G.G2, G.G1);
  if (T == NULL) return false;
  free(T);
  return true;
}


bool qtest_unique(query * Q, void * data)
{
  for (int i = QSTACK.grpSeps[QSTACK.grpCur]; i <= QSTACK.cur && QSTACK.stack[i] != Q; ++i) {
    int * P = Isomorphism(Q->G, QSTACK.stack[i]->G);
    if (P != NULL) {
      free(P);
      return false;
    }
  }
  return true;
}


bool qtest_minor(query * Q, void * data)
{
  graph_pair_t G = GetGraphPair(Q, data);
  int * T = Minor(G.G1, G.G2);
  if (T == NULL) return false;
  free(T);
  return true;
}


bool qtest_sub(query * Q, void * data)
{
  graph_pair_t G = GetGraphPair(Q, data);
  graph * C = Subgraph(G.G1, G.G2);
  if (C == NULL) return false;
  free_graph(C);
  return true;
}


bool qtest_isub(query * Q, void * data)
{
  graph_pair_t G = GetGraphPair(Q, data);
  int * C = InducedSubgraph(G.G1, G.G2);
  if (C == NULL) return false;
  free(C);
  return true;
}


bool qtest_deg(query * Q, void * data)
{
  MakeQueryStored(Q);
  int n = Q->G->n;
  for (int u = 0; u < n; ++u) {
    if (!IntSelMatch(data, Q->G->d[u])) {
      return false;
    }
  }
  return true;
}


bool qtest_forest(query * Q, void * data)
{
  MakeQueryStored(Q);
  param_dfs * p = dfs(Q->G, 0, NULL);
  int c = p->nc; // nb de cc
  free_param_dfs(p);
  return IntSelMatch(data, c) && CountEdges(Q->G) == Q->G->n - c;
}


bool qtest_biconnected(query * Q, void * data)
{
  MakeQueryStored(Q);
  param_dfs * p = dfs(Q->G, 0, NULL);
  int b = p->nc == 1 && p->na == 0 && Q->G->n > 2;
  free_param_dfs(p);
  return b;
}


bool qtest_ps1(query * Q, void * data)
{
  MakeQueryStored(Q);
  struct {
    int version, len;
    int vals[];
  } * testData = data;
  ps1_options options = { testData->version };
  if (testData->version == 3) {
    options.xDataLen = testData->len;
    options.xData = testData->vals;
  }
  path * P = new_path(Q->G, NULL, Q->G->n);
  int v = PS1(Q->G, P, options);
  free_path(P);
  return v;
}


bool qtest_tw2(query * Q, void * data)
{
  MakeQueryStored(Q);
  return Treewidth(Q->G, 0) <= 2;
}
