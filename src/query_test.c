#include "query_test.h"
#include "graph_conv.h"
#include "selectors.h"
#include "graph_path.h"
#include "path_finding.h"
#include "graph_output.h"
#include "cli_options.h"


typedef struct graph_pair {
  graph * G1, * G2;
} graph_pair_t;

static graph_pair_t GetGraphPair(query * Q, void * data)
{
  GenQueryGraph(Q);
  struct test_data {
    graph * G;
    bool has;
  } * test_data = (struct test_data *)data;
  return test_data->has ? (graph_pair_t){ test_data->G, Q->G } : (graph_pair_t){ Q->G, test_data->G };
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
{ return random() <= *(long *)data; }


bool qtest_prop(query * Q, void * data)
{
  struct test_data {
    qprop_t prop;
    intsel_t * sel;
  } * test_data = (struct test_data *)data;
  return IntSelMatch(test_data->sel, test_data->prop.prop(Q));
}


bool qtest_same_id(query * Q, void * data)
{
  struct test_data {
    int nbIds;
    int * ids;
  } * test_data = (struct test_data *)data;
  return BSEARCH(&Q->id, test_data->ids, test_data->nbIds, fcmp_int) != NULL;
}


bool qtest_iso(query * Q, void * data)
{
  GenQueryGraph(Q);
  graph_group * GG = (graph_group *)data;
  for (int i = 0; i < GG->n; ++i) {
    int * P = Isomorphism(Q->G, GG->g[i].G);
    if (P != NULL) {
      free(P);
      return true;
    }
  }
  return false;
}


bool qtest_unique(query * Q, void * data)
{
  for (int i = 1; i <= CLI_Q.cur && CLI_Q.stack[i] != Q; ++i) {
    int * P = Isomorphism(Q->G, CLI_Q.stack[i]->G);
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
  GenQueryGraph(Q);
  int n = Q->G->n;
  for (int u = 0; u < n; ++u) {
    if (!IntSelMatch((intsel_t *)data, Q->G->d[u])) {
      return false;
    }
  }
  return true;
}


bool qtest_forest(query * Q, void * data)
{
  GenQueryGraph(Q);
  param_dfs * p = dfs(Q->G, 0, NULL);
  int c = p->nc; // nb de cc
  free_param_dfs(p);
  return IntSelMatch((intsel_t *)data, c) && CountEdges(Q->G) == Q->G->n - c;
}


bool qtest_biconnected(query * Q, void * data)
{
  GenQueryGraph(Q);
  param_dfs * p = dfs(Q->G, 0, NULL);
  int b = p->nc == 1 && p->na == 0 && Q->G->n > 2;
  free_param_dfs(p);
  return b;
}


bool qtest_ps1(query * Q, void * data)
{
  GenQueryGraph(Q);
  path * P = new_path(Q->G, NULL, Q->G->n);
  int v = PS1(Q->G, P, *(int *)data);
  free_path(P);
  return v;
}


bool qtest_tw2(query * Q, void * data)
{
  GenQueryGraph(Q);
  return Treewidth(Q->G, 0) <= 2;
}
