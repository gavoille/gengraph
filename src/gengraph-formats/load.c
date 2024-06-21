#include "internal.h"
#include <gengraph/graphs/common.h>


int load(query * Q)
/*
  Graphe défini par sa description au format standard, dans un fichier ou directement
  dans Q->param.s. Il fonctionne forcément comme en mode QUERY_GRAPH, c'est-à-dire qu'à
  l'initialisation, il est chargé en mémoire dans la variable Q->G, et les tests
  d'adjacence sont émulés à partir de cette donnée.
*/
{
  if (Q->code == QUERY_INIT) {
    Q->G = (Q->param.i[0] == 1 ? String2Group : Path2Group)(Q->param.s, GCONV_AUTO_SHIFT | GCONV_SINGLE_GRAPH).G;
    if (!Q->G->sym) Q->directed = true; // si le graphe est asymétrique
  }

  return loaded(Q);
}


int group_load(query * Q)
{
  graph_group GG = (Q->param.i[0] == 1 ? String2Group : Path2Group)(Q->param.s, GCONV_AUTO_SHIFT).GG;
  Q->param.QLen = GG.n;
  ALLOC(Q->param.Q, GG.n);
  for (int i = 0; i < GG.n; ++i) {
    query * newQ = new_query();
    newQ->adj = &loaded;
    newQ->gName = Q->gName;
    newQ->gType = Q->gType;
    newQ->id = GG.g[i].id;
    newQ->G = GG.g[i].G;
    newQ->directed = !newQ->G->sym;
    Q->param.Q[i] = newQ;
  }
  return 0;
}
