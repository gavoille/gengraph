#include "common.h"
#include "../graph_adjacency.h"


int loaded(query * Q)
/* À utiliser lorsque le graphe est déjà chargé dans Q->G. */
{
  struct optim {
    int prevI, curN; // Q->i précédent, voisin en cours (N pour « neighbor »)
  };

  switch (Q->code) {
  case QUERY_INIT: {
    assert(Q->G != NULL);
    SortGraphIfNeeded(Q->G); // tri pour que GraphHasArc() utilise la recherche dichotomique
    INIT_OPTIM();
    RET_n(Q->G->n);
  }

  case QUERY_ADJ: {
    struct optim * optim = Q->data;
    if (optim->prevI < Q->i) {
      *optim = (struct optim){ Q->i }; // changement de sommet, remise de curN à zéro
    } else if (optim->prevI > Q->i) {
      goto not_in_order;
    }
    int curN = optim->curN;
    if (curN > 0 && Q->G->L[Q->i][curN - 1] >= Q->j) {
      goto not_in_order;
    }
    while (curN < Q->G->d[Q->i] && Q->G->L[Q->i][curN] < Q->j) {
      ++curN; // normalement exécuté au plus une fois, sauf pour les arêtes parallèles
    }
    optim->curN = curN;
    RET_a(curN < Q->G->d[Q->i] && Q->G->L[Q->i][curN] == Q->j);

  not_in_order:
    // zut, les adjacences ne sont pas demandées dans l'ordre, on n'a plus qu'à faire une recherche dichotomique
    RET_a(
      !Q->directed && Q->G->d[Q->i] > Q->G->d[Q->j] ? // en non orienté, on cherche dans la liste d'adjacence la plus courte
        GraphHasArc(Q->G, Q->j, Q->i) : GraphHasArc(Q->G, Q->i, Q->j)
    );
  }

  case QUERY_GRAPH:
    return 0;

  case QUERY_END:
    free_graph(Q->G), Q->G = NULL; // TODO : vraiment utile ?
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
    Q->G = (Q->param[0] == 1 ? String2Graph : Path2Graph)(Q->sparam, 2); // remplit Q->G à partir du fichier ou du texte
    if (Q->G->f > 0) { // si c'est une famille, on sélectionne le premier graphe
      graph * G = Q->G->G[0];
      Q->G->f--; Q->G->G[0] = Q->G->G[Q->G->f];
      free_graph(Q->G); // libère complètement la famille Q->G
      Q->G = G;
    }
    if (!Q->G->sym) Q->directed = true; // si le graphe est asymétrique
  }

  return loaded(Q);
}
