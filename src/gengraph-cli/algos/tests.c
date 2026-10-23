#include "tests.h"
#include <gengraph/comput/misc.h>
#include <gengraph/query.h>
#include <gengraph/algos/algos.h>
#include <gengraph/algos/path.h>
#include <gengraph/algos/exploration.h>


typedef struct graph_pair {
  graph * G1, * G2;
} graph_pair_t;

static graph_pair_t GetGraphPair(query * Q, qtest_t * test)
/* Renvoie le couple de graphes pour un test entre deux graphes. */
{
  MakeQueryStored(Q);
  MakeQueryStored(test->param.Q);
  return test->param.i[0] == 1 ? (graph_pair_t){ test->param.Q->G, Q->G } : (graph_pair_t){ Q->G, test->param.Q->G };
}


bool qtest_true(query * Q, qtest_t * test)
{
  (void)Q; (void)test;
  return true;
}


bool qtest_not(query * Q, qtest_t * test)
{
  qtest_t * subTest = test->param.t[0];
  return !subTest->fqtest(Q, subTest);
}


bool qtest_and(query * Q, qtest_t * test)
{
  qtest_t * * tests = test->param.t;
  return tests[0]->fqtest(Q, tests[0]) && tests[1]->fqtest(Q, tests[1]);
}


bool qtest_or(query * Q, qtest_t * test)
{
  qtest_t * * tests = test->param.t;
  return tests[0]->fqtest(Q, tests[0]) || tests[1]->fqtest(Q, tests[1]);
}


bool qtest_xor(query * Q, qtest_t * test)
{
  qtest_t * * tests = test->param.t;
  return tests[0]->fqtest(Q, tests[0]) != tests[1]->fqtest(Q, tests[1]);
}


bool qtest_random(query * Q, qtest_t * test)
{
  (void)Q;
  return RAND() < (uint32_t)(test->param.d[0] * ((uint32_t)INT_MAX + 1));
}


bool qtest_init(query * Q, qtest_t * test)
{
  (void)test;
  return Q->initialized;
}


bool qtest_store(query * Q, qtest_t * test)
{
  (void)test;
  return Q->methods == stored;
}


bool qtest_prop(query * Q, qtest_t * test)
{
  return IntSelMatch(test->param.sel, test->param.prop->prop(Q));
}


bool qtest_same_id(query * Q, qtest_t * test)
{
  return Q->id >= 0 && Q->id == test->param.i[0];
}


bool qtest_same(query * Q, qtest_t * test)
{ return IsSameGraph(Q, test->param.Q); }


bool qtest_iso(query * Q, qtest_t * test)
{
  graph_pair_t G = GetGraphPair(Q, test);
  int * T = Isomorphism(G.G2, G.G1);
  if (T == NULL) return false;
  free(T);
  return true;
}


bool qtest_minor(query * Q, qtest_t * test)
{
  graph_pair_t G = GetGraphPair(Q, test);
  int * T = Minor(G.G1, G.G2);
  if (T == NULL) return false;
  free(T);
  return true;
}


bool qtest_sub(query * Q, qtest_t * test)
{
  graph_pair_t G = GetGraphPair(Q, test);
  graph * C = Subgraph(G.G1, G.G2);
  if (C == NULL) return false;
  free_graph(C);
  return true;
}


bool qtest_isub(query * Q, qtest_t * test)
{
  graph_pair_t G = GetGraphPair(Q, test);
  int * C = InducedSubgraph(G.G1, G.G2);
  if (C == NULL) return false;
  free(C);
  return true;
}


bool qtest_deg(query * Q, qtest_t * test)
{
  MakeQueryStored(Q);
  int n = Q->G->n;
  for (int u = 0; u < n; ++u) {
    if (!IntSelMatch(test->param.sel, Q->G->d[u])) {
      return false;
    }
  }
  return true;
}


bool qtest_forest(query * Q, qtest_t * test)
{
  (void)test;
  MakeQueryStored(Q);
  param_dfs * p = dfs(Q->G, 0, NULL, NULL);
  int c = p->nc; // nb de cc
  free_param_dfs(p);
  return CountEdges(Q->G) == Q->G->n - c;
}


bool qtest_biconnected(query * Q, qtest_t * test)
{
  (void)test;
  MakeQueryStored(Q);
  param_dfs * p = dfs(Q->G, 0, NULL, NULL);
  int b = p->nc == 1 && p->na == 0 && Q->G->n > 2;
  free_param_dfs(p);
  return b;
}


bool qtest_chordal(query * Q, qtest_t * test)
{
  (void)test;
  MakeQueryStored(Q);
  int * order = LexBFS(Q->G);
  bool elimination = IsReversedEliminationOrder(Q->G, order);
  free(order);
  return elimination;
}


bool qtest_eulerian(query * Q, qtest_t * test)
{
  (void)test;
  MakeQueryStored(Q);
  if (!Q->G->sym) {
    return false;
  }
  undir_eulerian_props props = GetUndirEulerianProps(Q->G);
  free(props.degCumuls);
  return props.nbOddDegs == 0 || props.nbOddDegs == 2;
}


bool qtest_ps1(query * Q, qtest_t * test)
{
  MakeQueryStored(Q);
  ps1_options options = { .version = test->param.i[0] };
  if (options.version == 3) {
    options.xDataLen = test->param.i[1];
    options.xData = test->param.i + 2;
  }
  path * P = new_path(Q->G, NULL, Q->G->n);
  bool v = PS1(Q->G, P, options);
  free_path(P);
  return v;
}


bool qtest_tw2(query * Q, qtest_t * test)
{
  (void)test;
  MakeQueryStored(Q);
  return Treewidth(Q->G, false) <= 2;
}
