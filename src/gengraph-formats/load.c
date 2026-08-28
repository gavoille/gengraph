#include "in.h"
#include <gengraph/query.h>


int load(query * Q)
/*
  Graphe défini par sa description au format standard, dans un fichier
  ou directement dans Q->param.s[0]. C'est un graphe utilisant "stored",
  c'est-à-dire qu'à l'initialisation, il est chargé en mémoire dans la
  variable Q->G, et les tests d'adjacence sont émulés à partir de cette
  donnée.
*/
{
  if (Q->code == QUERY_INIT) {
    Q->G = Stream2Group(Q->param.is, Q->param.sel, GCONV_SINGLE_GRAPH).G;
    if (Q->refs <= 1) {
      hm_i_close(Q->param.is);
    }
    if (!Q->customDirected) {
      Q->directed = !Q->G->sym;
    }
  }

  return stored(Q);
}


int group_load(query * Q)
{
  graph_group GG = Stream2Group(Q->param.is, Q->param.sel, 0).GG;
  Q->param.QLen = GG.n;
  ALLOC(Q->param.Q, GG.n);
  for (int i = 0; i < GG.n; ++i) {
    query * newQ = new_query();
    newQ->methods = &stored;
    newQ->fast = Q->fast;
    newQ->loop = Q->loop;
    newQ->gName = Q->gName;
    newQ->gType = Q->gType;
    newQ->id = GG.g[i].id;
    newQ->G = GG.g[i].G;
    newQ->directed = !newQ->G->sym;
    Q->param.Q[i] = newQ;
  }
  free(GG.g);
  return 0;
}
