#include "query.h"
#include "graph.h"
#include "xy.h"
#include "algos/algos.h"


extern inline bool QueryAdj(query * Q, int i, int j);
extern inline bool QueryAdjOrdered(query * Q, int i, int j);


query * new_query(void)
{
  NALLOCO(query, Q, {
    .id = -1, .refs = 1,
    .inheritedSeed = true,
    .i = -1, .j = -1,
    .n = -1, .d = -1, .a = -1,
  });
  return Q;
}

query * clone_query(query const * Q)
/* Clone une requête qui n'a pas commencé à être traitée. */
{
  NALLOCO(query, Q2, *Q);

  if (Q->xy != NULL) {
    Q2->xy = clone_query_xy(Q->xy, Q->n);
  }

  ALLOC(Q2->param.i, Q2->param.iLen);
  memcpy(Q2->param.i, Q->param.i, Q2->param.iLen * sizeof(*Q2->param.i));
  ALLOC(Q2->param.d, Q2->param.dLen);
  memcpy(Q2->param.d, Q->param.d, Q2->param.dLen * sizeof(*Q2->param.d));
  if (Q->param.s != NULL) {
    Q2->param.s = strdup(Q->param.s);
  }
  if (Q->param.s2 != NULL) {
    Q2->param.s2 = strdup(Q->param.s2);
  }
  ALLOCZ(Q2->param.Q, Q2->param.QLen, clone_query(Q->param.Q[_i]));
  if (Q->param.sel != NULL) {
    Q2->param.sel = clone_intsel(Q->param.sel);
  }

  if (Q->G != NULL) {
    Q2->G = clone_graph(Q->G);
  }

  return Q2;
}

void free_query(query * Q)
{
  if (Q == NULL) return;
  --Q->refs;
  if (Q->refs > 0) return;
  free_query_xy(Q->xy);
  free(Q->param.i);
  free(Q->param.d);
  free(Q->param.s);
  free(Q->param.s2);
  for (int i = 0; i < Q->param.QLen; ++i) {
    free_query(Q->param.Q[i]);
  }
  free(Q->param.Q);
  free_intsel(Q->param.sel);
  free(Q);
}


void QueryInit(query * Q)
/*
  Initialise une requête. Il ne faut alors plus modifier son paramétrage
  (Q->param).
*/
{
  if (Q->isInitialized) {
    return;
  }

  if (QueryCall(Q, INIT) != 0 && Q->error != GGERR_NOTHING) { // exécute l'init, vérifie code erreur
    FatalError(Q->error);
  }

  Q->isInitialized = true;

  if (Q->xy != NULL && Q->xy->pos == NULL) {
    InitXY(Q); // utile même pour les algorithmes (-check bellman)
  }
}

void QueryReinit(query * Q, query_edge_data * data)
/*
  Désalloue et réinitialise la requête et les données pour QueryEdge().
  Aussi bien la requête que les données peuvent être omises (avec NULL).
*/
{
  if (Q != NULL) {
    QueryCall(Q, REINIT);
  }
  if (data != NULL) {
    free(data->L);
    *data = (query_edge_data){};
  }
}

bool QueryEdge(query * Q, query_edge_data * data)
/*
  Générateur d'arêtes pour un graphe (c-à-d une requête). Il doit être
  appelé avec une instance de query_edge_data en paramètre, qui a dû
  être initialisée avec {} (des accolades vides).

  Au premier appel, cette fonction cherche quel mode est disponible :
  QUERY_EDGE, QUERY_LIST ou, au pire, QUERY_ADJ. Aux appels suivants,
  le mode trouvé est réutilisé.

  La fonction renvoie vrai tant qu'une arête est trouvée, faux lorsqu'il
  n'y en a plus.

  Cette fonction risque de laisser un résidu (data->L) si elle n'est
  pas appelée jusqu'au bout. Dans le cas par exemple d'une opération
  utilisant QueryEdge(), il faut appeler QueryReinit(Q, data) dans son
  cas QUERY_END pour être sûr que ce résidu sera éliminé.
*/
{
  switch (data->mode) {
  case QUERY_INIT:
    if (Q->n <= 0) {
      // il ne peut y avoir aucune arête
      return false;
    } else if (QueryCall(Q, EDGE) == 0) {
      // un générateur d'arêtes est disponible
      data->mode = QUERY_EDGE;
      return Q->i >= 0 && Q->j >= 0;
    } else if (Q->i = 0, QueryCall(Q, LIST) == 0) {
      // la liste d'adjacence est disponible
      data->mode = QUERY_LIST;
      data->i = 0;
      data->L = Q->L;
      data->d = Q->d;
      data->a = 0;
      if (Q->d == 0) {
        return QueryEdge(Q, data);
      }
      Q->i = 0, Q->j = data->L[0];
      return true;
    }
    // seulement les adjacences sont disponibles
    data->mode = QUERY_ADJ;
    data->i = 0, data->j = -1;
    return QueryEdge(Q, data);

  case QUERY_ADJ:
    do {
      while (true) {
        ++data->j;
        if (data->j >= Q->n) break;
        if (QueryAdj(Q, data->i, data->j)) {
          Q->i = data->i, Q->j = data->j;
          return true;
        }
      }
      ++data->i;
      data->j = Q->directed ? -1 : data->i - 1;
    } while (data->i < Q->n);
    return false;

  case QUERY_EDGE:
    QueryCall(Q, EDGE);
    return Q->i >= 0 && Q->j >= 0;

  case QUERY_LIST:
    while (true) {
      ++data->a;
      if (data->a < data->d) {
        Q->i = data->i, Q->j = data->L[data->a];
        if (!Q->directed && Q->i > Q->j) {
          // en mode non orienté, les arêtes sont doublées, alors on ne prend que si i<=j
          continue;
        }
        return true;
      }
      free(data->L);
      ++data->i;
      if (data->i >= Q->n) {
        data->L = NULL;
        return false;
      }
      Q->i = data->i;
      QueryCall(Q, LIST);
      data->L = Q->L;
      data->d = Q->d;
      data->a = -1;
    }
  }

  return false;
}

void QueryList(query * Q, int i)
/*
  Exécute QUERY_LIST pour une requête, ou bien l'émule avec QUERY_ADJ si
  indisponible.
*/
{
  Q->i = i;
  if (QueryCall(Q, LIST) != 0) {
    ALLOC(Q->L, Q->n);
    Q->d = 0;
    int j = 0;
    if (!Q->directed) { // on évite d'avoir à appeler QueryAdjOrdered en gérant l'inversion à la main
      for (; j < i; ++j) {
        if (QueryAdj(Q, j, i)) {
          Q->L[Q->d] = j;
          ++Q->d;
        }
      }
    }
    for (; j < Q->n; ++j) {
      if (QueryAdj(Q, i, j)) {
        Q->L[Q->d] = j;
        ++Q->d;
      }
    }
    REALLOC(Q->L, Q->d);
  }
}

string QueryName(query * Q, int i)
/*
  Fournit le nom associé à un sommet, en fonction de Q->label. Seul le cas
  Q->label=1 conduit à l'exécution de QUERY_NAME.

  Cette fonction est susceptible d'être appelée récursivement si
  Q->label=1.
*/
{
  sprintf(Q->name, "%d", i); // par défaut name="i"
  if (Q->label == 1) {
    Q->i = i;
    QueryCall(Q, NAME); // éventuellement, ne fait rien
  } else if (Q->label == 3 && Q->xy != NULL) {
    sprintf(Q->name, "(%lg,%lg)", Q->xy->pos[i].x, Q->xy->pos[i].y);
  }
  return Q->name;
}

void QueryEnd(query * Q)
/* Termine une requête. Centralise certaines désallocations. */
{
  if (!Q->isInitialized || Q->refs > 1) {
    return;
  }

  QueryCall(Q, END);

  free(Q->data);
  Q->data = NULL;
  free_graph(Q->G);
  Q->G = NULL;

  Q->isInitialized = false;
}


graph * GenQueryGraphNoInitEnd(query * Q)
/*
  Génère et renvoie le graphe correspondant à une requête,
  en utilisant ou non le mode -fast comme spécifié dans la requête.
*/
{
  graph * G = new_graph(Q->n);
  G->sym = false;
  DegreesZero(G);

  if (Q->genMode == GENMODE_FAST) { // mode -fast
    memset(G->L, 0, G->n * sizeof(*G->L)); // pour le bon fonctionnement de REALLOC()
    NALLOC0(int, dAlloc, G->n); // espace alloué pour chaque sommet

    query_edge_data qe_data = {};
    while (QueryEdge(Q, &qe_data)) {
      if (G->d[Q->i] >= dAlloc[Q->i]) {
        dAlloc[Q->i] = max(4, dAlloc[Q->i] * 3 / 2);
        REALLOC(G->L[Q->i], dAlloc[Q->i]);
      }
      G->L[Q->i][G->d[Q->i]] = Q->j;
      ++G->d[Q->i];
    }

    free(dAlloc);
    for (int i = 0; i < G->n; ++i) {
      REALLOC(G->L[i], G->d[i]);
    }

  } else { // mode normal
    for (int i = 0; i < Q->n; ++i) {
      ALLOC(G->L[i], G->n);
      for (int j = Q->directed ? 0 : i; j < Q->n; ++j) {
        if (QueryAdj(Q, i, j)) AddArc(G, i, j);
      }
      REALLOC(G->L[i], G->d[i]);
    }
  }

  if (!Q->directed) MakeGraphSym(G); // nécessaire pour certains algorithmes et opérations

  return G;
}

graph * GenQueryGraph(query * Q)
/*
  Comme GenQueryGraph(Q), mais se préoccupe en plus d'initialiser
  et de terminer la requête.

  Cette fonction n'appelle pas elle-même free_query(Q). Néanmoins,
  après son exécution, la requête est de toute façon à nettoyer par
  un appel à free_query(Q).
*/
{
  QueryInit(Q);
  graph * G = GenQueryGraphNoInitEnd(Q);
  QueryEnd(Q);
  return G;
}


void MakeQueryStored(query * Q)
/*
  Utilise GenQueryGraph(Q) pour faire une requête stored. C'est utile
  notamment pour -store, -prop et -test.
*/
{
  if (Q->adj == stored) return;
  QueryInit(Q);
  graph * G = GenQueryGraphNoInitEnd(Q);

  query * Q2 = new_query();
  Q2->gName = "stored";
  Q2->gType = "";
  Q2->seed = Q->seed;
  Q2->inheritedSeed = false;
  Q2->rng = Q->rng;
  Q2->auxRng = Q->auxRng;
  Q2->id = Q->id;
  Q2->directed = Q->directed;
  Q2->n = Q->n;
  if (Q->xy != NULL) {
    Q2->xy = clone_query_xy(Q->xy, Q->n);
    Q2->xy->type = XY_USER;
  }

  SWAP(*Q, *Q2);

  Q->adj = stored;
  Q->genMode = GENMODE_FAST;
  Q->G = G;
}
