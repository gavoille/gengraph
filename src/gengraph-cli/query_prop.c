#include "query_prop.h"
#include "args.h"
#include <gengraph/algos/algos.h>
#include <gengraph/algos/exploration.h>
#include <gengraph/query.h>


static int qprop_stack(query * Q)
{ return QSTACK.cur; }


static int qprop_id(query * Q)
{ return Q->id; }


static int qprop_groups(query * Q)
{ return QSTACK.grpCur + 1; }


static int qprop_group_size(query * Q)
{ return QSTACK.cur - QSTACK.grpSeps[QSTACK.grpCur] + 1; }


static int qprop_order(query * Q)
{
  MakeQueryStored(Q);
  return Q->G->n;
}


static int qprop_size(query * Q)
{
  MakeQueryStored(Q);
  return CountEdges(Q->G);
}


static int qprop_cc(query * Q)
{
  MakeQueryStored(Q);
  param_dfs * p = dfs(Q->G, 0, NULL);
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
  // FIXME : peut-on faire pareil que radius et girth avec clean ?
  for (int u = 0; u < n; ++u) {
    param_bfs * p = bfs(Q->G, u, NULL);
    x = max(x, p->radius);
    int pn = p->n;
    free_param_bfs(p);
    if (pn < n) return -1; // non connexe
  }
  return x;
}


static int qprop_degenerate(query * Q)
{
  MakeQueryStored(Q);
  int x;
  free(Prune(Q->G, &x, 0));
  return x;
}


static int qprop_gcolor(query * Q)
{
  MakeQueryStored(Q);
  int * T = Prune(Q->G, NULL, 0);
  int * C = GreedyColor(Q->G, T);
  free(T);
  free(C);
  return 1 + Q->G->int1;
}


static int qprop_cutvertex(query * Q)
{
  MakeQueryStored(Q);
  param_dfs * p = dfs(Q->G, 0, NULL);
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
  int const n=Q->G->n;
  NALLOC(int*,D,n);

  // calcule la matrice de distance D[][]
  for(int u=0;u<n;u++){
    param_bfs *p=bfs(Q->G,u,NULL); // Dijkstra
    if(p->n<n){ // remplace -1 par +∞
      for(int v=0;v<n;v++) if(p->D[v]<0) p->D[v]=INT_MAX;
    }
    D[u]=p->D;
    p->D=NULL; // évite la désallocation
    free_param_bfs(p);
  }

  int h=0;
  // pour tous les quadruplets {u,v,x,y}
  for(int u=0;u<n;u++)
    for(int v=u+1;v<n;v++)
      for(int x=v+1;x<n;x++)
        for(int y=x+1;y<n;y++){
          int d1=D[u][v]+D[x][y],
            d2=D[u][x]+D[v][y],
            d3=D[u][y]+D[v][x];
          if(d1<d2) SWAP(d1,d2);
          if(d1<d3) SWAP(d1,d3);
          if(d2<d3) d2=d3; // on se fiche de d3
          if(d1-d2>h) h=d1-d2;
        }

  FREE2(D,n); // efface la matrice de distances
  if(h==INT_MAX) h=-1; // cela ne peut jamais arriver (TODO : pas clair, assert() ?)
  return h;
}


static int qprop_tw(query * Q)
{
  MakeQueryStored(Q);
  return Treewidth(Q->G, 1);
}


static int qprop_clique(query * Q)
{
  MakeQueryStored(Q);
  int * C = MaximumClique(Q->G), z = 0;
  while (C[z] >= 0) ++z;
  free(C);
  return z;
}


#define PROP(prop) { #prop, &qprop_##prop }

qprop_t const QPROPS[] = {
    PROP(stack), PROP(id), PROP(groups), { "group-size", &qprop_group_size }, PROP(order), PROP(size), PROP(cc),
    PROP(degmin), PROP(degmax), PROP(radius), PROP(diameter), PROP(degenerate), PROP(gcolor), PROP(girth),
    { "cut-vertex", &qprop_cutvertex }, PROP(tw), PROP(hyper), PROP(clique),
    {} // élément vide pour détecter la fin
  };
