#include "query_test.h"
#include "graph_conv.h"
#include "query.h"
#include "range.h"
#include "graph_path.h"
#include "path_finding.h"
#include "cli_options.h"


typedef struct graph_pair {
  graph * G1, * G2;
} graph_pair_t;

static graph_pair_t GetGraphPair(query * Q, void * data)
{
  struct test_data {
    graph * G;
    bool has;
  } * test_data = (struct test_data *)data;
  return test_data->has ? (graph_pair_t){ test_data->G, Q->G } : (graph_pair_t){ Q->G, test_data->G };
}


bool test_true(query * Q, void * data)
{ return true; }


bool test_not(query * Q, void * data)
{
  query_test_t * subTest = (query_test_t *)data;
  return !subTest->test(Q, subTest->data);
}


bool test_random(query * Q, void * data)
{ return RANDbit(); }


bool test_prop(query * Q, void * data)
{
  struct test_data {
    query_prop_t prop;
    int * range;
  } * test_data = (struct test_data *)data;
  return InRange(test_data->prop.prop(Q), test_data->range);
}


bool test_same_id(query * Q, void * data)
{
  struct test_data {
    int nbIds;
    int * ids;
  } * test_data = (struct test_data *)data;
  return BSEARCH(&Q->id, test_data->ids, test_data->nbIds, fcmp_int) != NULL;
}


bool test_iso(query * Q, void * data)
{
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


bool test_unique(query * Q, void * data)
{
  int i = Q == CLI_Q.stack[CLI_Q.cur] ? CLI_Q.cur : *(int *)data - 1;
  *(int *)data = i;
  for (++i; i <= CLI_Q.cur; ++i) {
    int * P = Isomorphism(Q->G, CLI_Q.stack[i]->G);
    if (P != NULL) {
      free(P);
      return false;
    }
  }
  return true;
}


bool test_minor(query * Q, void * data)
{
  graph_pair_t G = GetGraphPair(Q, data);
  int * T = Minor(G.G1, G.G2);
  if (T == NULL) return false;
  free(T);
  return true;
}


bool test_sub(query * Q, void * data)
{
  graph_pair_t G = GetGraphPair(Q, data);
  graph * C = Subgraph(G.G1, G.G2);
  if (C == NULL) return false;
  free_graph(C);
  return true;
}


bool test_isub(query * Q, void * data)
{
  graph_pair_t G = GetGraphPair(Q, data);
  int * C = InducedSubgraph(G.G1, G.G2);
  if (C == NULL) return false;
  free(C);
  return true;
}


bool test_deg(query * Q, void * data)
{
  int n = Q->G->n;
  for (int u = 0; u < n; ++u) {
    if (!InRange(Q->G->d[u], (int *)data)) {
      return false;
    }
  }
  return true;
}


bool test_forest(query * Q, void * data)
{
  param_dfs * p = dfs(Q->G, 0, NULL);
  int c = p->nc; // nb de cc
  free_param_dfs(p);
  return InRange(c, (int *)data) && CountEdges(Q->G) == Q->G->n - c;
}


bool test_biconnected(query * Q, void * data)
{
  param_dfs * p = dfs(Q->G, 0, NULL);
  int b = p->nc == 1 && p->na == 0 && Q->G->n > 2;
  free_param_dfs(p);
  return b;
}


bool test_ps1(query * Q, void * data)
{
  path * P = new_path(Q->G, NULL, Q->G->n);
  int v = PS1(Q->G, P, *(int *)data);
  free_path(P);
  return v;
}


bool test_tw2(query * Q, void * data)
{ return Treewidth(Q->G, 0) <= 2; }
