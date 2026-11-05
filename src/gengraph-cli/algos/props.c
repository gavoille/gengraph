#include "props.h"
#include "../util.h"
#include <gengraph/algos/algos.h>
#include <gengraph/algos/exploration.h>
#include <gengraph/query.h>
#include <gengraph/graph.h>


static int qprop_stack(query * Q)
{
  (void)Q;
  return QSTACK.cur + 1;
}


static int qprop_id(query * Q)
{ return Q->id; }


static int qprop_grp_id(query * Q)
{
  (void)Q;
  return QSTACK.grpCur < 0 ? -2 : QSTACK.groupSeps[QSTACK.grpCur].id;
}


static int qprop_groups(query * Q)
{
  (void)Q;
  int nbGroups = 0;
  for (int grp = 0; grp <= QSTACK.grpCur; ++grp) {
    if (QSTACK.groupSeps[grp].type == GROUP_OPENING) {
      ++nbGroups;
    }
  }
  return nbGroups;
}


static int qprop_grp_size(query * Q)
{
  (void)Q;
  return GetCurrentGroupInfo(true).nbQ;
}


static int qprop_cl_grp_size(query * Q)
{
  (void)Q;
  if (!HasClosedGroupAtEnd()) {
    return -1;
  }
  return QSTACK.groupSeps[QSTACK.grpCur].pos - QSTACK.groupSeps[QSTACK.grpCur - 1].pos;
}


static int qprop_order(query * Q)
{
  QueryInit(Q);
  return Q->n;
}


static int qprop_size(query * Q)
{ return CountQueryEdges(Q); }


static int qprop_loop_v(query * Q)
{
  QueryInit(Q);
  int result = 0;
  for (int i = 0; i < Q->n; ++i) {
    if (QueryAdj(Q, i, i) > 0) {
      ++result;
    }
  }
  return result;
}


static int qprop_multi_e(query * Q)
{
  QueryInit(Q);
  int result = 0;
  if (Q->fast) {
    NALLOC0(int, counts, Q->n);
    for (int i = 0; i < Q->n; ++i) {
      QueryList(Q, i);
      for (int a = 0; a < Q->d; ++a) {
        int j = Q->L[a];
        if (Q->directed || i <= j) {
          ++counts[j];
          if (counts[j] == 2) {
            ++result;
          }
        }
      }
      for (int a = 0; a < Q->d; ++a) {
        counts[Q->L[a]] = 0;
      }
      free(Q->L);
    }
    free(counts);
  } else {
    for (int i = 0; i < Q->n; ++i) {
      for (int j = Q->directed ? 0 : i; j < Q->n; ++j) {
        if (QueryAdj(Q, i, j) > 1) {
          ++result;
        }
      }
    }
  }
  return result;
}


static int qprop_cc(query * Q)
{
  MakeQueryStored(Q);
  param_dfs * p = dfs(Q->G, 0, NULL, NULL);
  int nbCC = p->nc;
  free_param_dfs(p);
  return nbCC;
}


static int qprop_degmin(query * Q)
{
  MakeQueryStored(Q);
  return ExtremeDegree(Q->G, false);
}


static int qprop_degmax(query * Q)
{
  MakeQueryStored(Q);
  return ExtremeDegree(Q->G, true);
}


static int qprop_radius(query * Q)
{
  MakeQueryStored(Q);
  int const n = Q->G->n;
  int x = n - 1;
  param_bfs * p = new_param_bfs();
  p->clean = 1;
  for (int u = 0; u < n; ++u) {
    bfs(Q->G, u, p);
    if (p->n < n) { x = -1; break; } // non connexe
    x = min(x, p->radius);
  }
  free_param_bfs(p);
  return x;
}


static int qprop_diameter(query * Q)
{
  MakeQueryStored(Q);
  int const n = Q->G->n;
  int x = -1;
  param_bfs * p = new_param_bfs();
  p->clean = 1;
  for (int u = 0; u < n; ++u) {
    bfs(Q->G, u, p);
    x = max(x, p->radius);
    int pn = p->n;
    if (pn < n) {
      x = -1; // non connexe
      break;
    }
  }
  free_param_bfs(p);
  return x;
}


static int qprop_degenerate(query * Q)
{
  MakeQueryStored(Q);
  int x;
  free(Prune(Q->G, &x, false));
  return x;
}


static int qprop_gcolor(query * Q)
{
  MakeQueryStored(Q);
  int * T = Prune(Q->G, NULL, false);
  int * C = GreedyColor(Q->G, T);
  free(T);
  free(C);
  return 1 + Q->G->int1;
}


static int qprop_cutvertex(query * Q)
{
  MakeQueryStored(Q);
  param_dfs * p = dfs(Q->G, 0, NULL, NULL);
  int x = p->na;
  free_param_dfs(p);
  return x;
}


static int qprop_girth(query * Q)
{
  MakeQueryStored(Q);
  int const n = Q->G->n;
  int x = 1 + n;
  param_bfs * p = new_param_bfs();
  p->clean = 1;
  for (int u = 0; u < n; ++u) {
    bfs(Q->G, u, p);
    if (p->cycle > 0) x = min(x, p->cycle);
  }
  free_param_bfs(p);
  if (x > n) x = -1; // aucun cycle trouvé
  return x;
}


static int qprop_hyper(query * Q)
{
  MakeQueryStored(Q);
  return Hyperbolicity(Q->G);
}


static int qprop_tw(query * Q)
{
  MakeQueryStored(Q);
  return Treewidth(Q->G, true);
}


static int qprop_clique(query * Q)
{
  MakeQueryStored(Q);
  int * C = MaximumClique(Q->G), z = 0;
  while (C[z] >= 0) ++z;
  free(C);
  return z;
}


qprop_t const QPROPS[] = {
  { "stack", &qprop_stack },
  { "id", &qprop_id },
  { "groups", &qprop_groups },
  { "grp-id", &qprop_grp_id },
  { "grp-size", &qprop_grp_size },
  { "cl-grp-size", &qprop_cl_grp_size },
  { "order", &qprop_order },
  { "vertices", &qprop_order },
  { "size", &qprop_size },
  { "edges", &qprop_size },
  { "loop-v", &qprop_loop_v },
  { "multi-e", &qprop_multi_e },
  { "cc", &qprop_cc },
  { "degmin", &qprop_degmin },
  { "degmax", &qprop_degmax },
  { "radius", &qprop_radius },
  { "diameter", &qprop_diameter },
  { "degenerate", &qprop_degenerate },
  { "gcolor", &qprop_gcolor },
  { "girth", &qprop_girth },
  { "cut-vertex", &qprop_cutvertex },
  { "tw", &qprop_tw },
  { "hyper", &qprop_hyper },
  { "clique", &qprop_clique },
};

size_t const NB_QPROPS = array_len(QPROPS);
