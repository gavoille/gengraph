#include "in.h"
#include <gengraph/comput/misc.h>
#include <gengraph/syntax/selectors.h>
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
    intsel_t * sel = NULL;
    HM_IStream * is = OpenIFile(Q->param.s[0], &sel, Q->param.i[0] == 1);
    if (sel == NULL) {
      sel = Q->param.sel;
      Q->param.sel = NULL;
    }
    Q->G = Stream2Group(is, sel, GCONV_SINGLE_GRAPH).G;
    hm_i_close(is);
    free_intsel(sel);
    if (!Q->customDirected) {
      Q->directed = !Q->G->sym;
    }
  }

  return stored(Q);
}


int group_load(query * Q)
{
  intsel_t * sel = NULL;
  HM_IStream * is = OpenIFile(Q->param.s[0], &sel, Q->param.i[0] == 1);
  if (sel == NULL) {
    sel = Q->param.sel;
    Q->param.sel = NULL;
  }
  graph_group GG = Stream2Group(is, sel, 0).GG;
  hm_i_close(is);
  free_intsel(sel);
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
