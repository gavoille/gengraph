#include "format.h"
#include <gengraph-lib/graphs/common.h>
#include <gengraph-lib/algos/algos.h>


int loaded(query * Q)
/* À utiliser lorsque le graphe est déjà chargé dans Q->G. */
{
  struct optim {
    struct loaded_optim optim;
  };

  switch (Q->code) {
  case QUERY_INIT: {
    assert(Q->G != NULL);
    SortGraphIfNeeded(Q->G); // pour optimisation de QUERY_ADJ
    if (Q->data == NULL) { // les fonctions d'adjacence utilisant loaded() peuvent avoir leur propre « optim »
      INIT_OPTIM();
    }
    RET_n(Q->G->n);
  }

  case QUERY_ADJ: {
    struct loaded_optim * optim = Q->data;
    register int i = Q->i, j = Q->j;
    if (optim->prevI < i) {
      *optim = (struct loaded_optim){ i }; // changement de sommet, remise de curN à zéro
    } else if (optim->prevI > i) {
      goto not_in_order;
    }
    int curN = optim->curN;
    if ((curN > 0 && Q->G->L[i][curN - 1] >= j) || (curN < Q->G->d[i] && Q->G->L[i][curN] + 1 < j)) {
      goto not_in_order;
    }
    while (curN < Q->G->d[i] && Q->G->L[i][curN] < j) {
      ++curN; // exécuté au plus une fois, sauf pour les arêtes parallèles
    }
    optim->curN = curN;
    RET_a(curN < Q->G->d[i] && Q->G->L[i][curN] == j);

  not_in_order:
    // zut, les adjacences ne sont pas demandées dans l'ordre, on n'a plus qu'à faire une recherche dichotomique
    RET_a(
      // si le graphe est symétrique, on cherche dans la liste d'adjacence la plus courte
      Q->G->sym && Q->G->d[i] > Q->G->d[j] ?
        GraphHasArc(Q->G, j, i) : GraphHasArc(Q->G, i, j)
    );
  }

  case QUERY_GRAPH:
  case QUERY_END:
    return 0;
  }

  return 1;
}


int load(query * Q)
/*
  Graphe défini par sa description au format standard, dans un fichier ou directement
  dans Q->sparam. Il fonctionne forcément comme en mode QUERY_GRAPH, c'est-à-dire qu'à
  l'initialisation, il est chargé en mémoire dans la variable Q->G, et les tests
  d'adjacence sont émulés à partir de cette donnée.
*/
{
  if (Q->code == QUERY_INIT) {
    Q->G = (Q->param[0] == 1 ? String2Group : Path2Group)(Q->sparam, GCONV_AUTO_SHIFT | GCONV_SINGLE_GRAPH).G;
    if (!Q->G->sym) Q->directed = true; // si le graphe est asymétrique
  }

  return loaded(Q);
}


int graphgroup_load(query * Q)
{
  graph_group GG = (Q->param[0] == 1 ? String2Group : Path2Group)(Q->sparam, GCONV_AUTO_SHIFT).GG;
  Q->QparamLen = GG.n;
  ALLOC(Q->Qparam, GG.n);
  for (int i = 0; i < GG.n; ++i) {
    query * newQ = new_query();
    newQ->adj = &loaded;
    newQ->gName = Q->gName;
    newQ->id = GG.g[i].id + Q->param[1];
    newQ->G = GG.g[i].G;
    newQ->directed = !newQ->G->sym;
    Q->Qparam[i] = newQ;
  }
  return 0;
}
