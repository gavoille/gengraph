#include "query.h"
#include "syntax/selectors.h"
#include "graph.h"
#include "xy.h"
#include "algos/algos.h"


extern inline int QueryAdj(query * Q, int i, int j);
extern inline int QueryAdjOrdered(query * Q, int i, int j);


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

query * clone_query(query * Q)
/* Clone une requête qui n'a pas commencé à être traitée. */
{
  if (Q == NULL) {
    return NULL;
  }

  if (Q->initialized) {
    ++Q->refs;
    return Q;
  }

  NALLOCO(query, Q2, *Q);

  Q2->gName = StrDup(Q->gName);

  if (Q->xy != NULL) {
    Q2->xy = clone_query_xy(Q->xy, Q->n);
  }

  if (Q2->param.iLen > 0) {
    ALLOC(Q2->param.i, Q2->param.iLen);
    hm_memcpy(Q2->param.i, Q->param.i, Q2->param.iLen);
  }
  if (Q2->param.dLen > 0) {
    ALLOC(Q2->param.d, Q2->param.dLen);
    hm_memcpy(Q2->param.d, Q->param.d, Q2->param.dLen);
  }
  ALLOCZ(Q2->param.s, Q2->param.sLen, StrDup(Q->param.s[_i]));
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
  if (Q->initialized) {
    QueryCall(Q, END);
  }
  free(Q->gName);
  free_query_xy(Q->xy);
  free(Q->param.i);
  free(Q->param.d);
  for (size_t i = 0; i < Q->param.sLen; ++i) {
    free(Q->param.s[i]);
  }
  free(Q->param.s);
  for (size_t i = 0; i < Q->param.QLen; ++i) {
    free_query(Q->param.Q[i]);
  }
  free(Q->param.Q);
  free_intsel(Q->param.sel);
  free(Q->data);
  free_graph(Q->G);
  free(Q);
}


static void CheckAlloc(int * alloc, int size, int * * array)
{
  if (size >= *alloc) {
    *alloc = max(4, *alloc * 3 / 2);
    REALLOC(*array, *alloc);
  }
}

void QueryInit(query * Q)
/*
  Initialise une requête (si elle n'avait pas déjà été initialisée). Il
  ne faut alors plus modifier son paramétrage.
*/
{
  assert(!Q->isGroup);

  if (Q->initialized) {
    QueryReinit(Q, NULL);

  } else {
    QueryCall(Q, INIT);
    Q->initialized = true;

    if (Q->xy != NULL && (Q->xy->pos == NULL || Q->xy->xyMain.type == XY_USER)) {
      // certains graphes appellent déjà InitXY(Q), mais il faut faire
      // les post-traitements pour ceux n'appelant que UserXY(Q)
      InitXY(Q);
    }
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
      while (data->a <= 0) {
        ++data->j;
        if (data->j >= Q->n) break;
        data->a = QueryAdj(Q, data->i, data->j);
      }
      if (data->a > 0) {
        --data->a;
        Q->i = data->i, Q->j = data->j;
        return true;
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
    int * L = NULL; // on n'agit pas directement sur Q->L et Q->d au cas où les appels les modifient
    int d = 0, dAlloc = 0, j = 0;
    if (!Q->directed) { // on évite d'avoir à appeler QueryAdjOrdered en gérant l'inversion à la main
      for (; j < i; ++j) {
        int a = QueryAdj(Q, j, i);
        for (int k = 0; k < a; ++k) {
          CheckAlloc(&dAlloc, d, &L);
          L[d] = j;
          ++d;
        }
      }
    }
    for (; j < Q->n; ++j) {
      int a = QueryAdj(Q, i, j);
      for (int k = 0; k < a; ++k) {
        CheckAlloc(&dAlloc, d, &L);
        L[d] = j;
        ++d;
      }
    }
    Q->d = d;
    REALLOC(L, d);
    Q->L = L;
  }
}

char * QueryName(query * Q, int i)
/*
  Fournit le nom associé à un sommet, en fonction de Q->label. Seul le
  cas Q->label=1 conduit à l'exécution de QUERY_NAME.

  Cette fonction est susceptible d'être appelée récursivement si
  Q->label=1.
*/
{
  sprintf(Q->name, "%d", i); // par défaut name="i"
  if (Q->label == 1) {
    Q->i = i;
    QueryCall(Q, NAME); // éventuellement, ceci ne fait rien
  } else if (Q->label == 3 && Q->xy != NULL) {
    if (Q->xy->round >= DBL_DIG) {
      sprintf(Q->name, "(%lg,%lg)", Q->xy->pos[i].x, Q->xy->pos[i].y);
    } else {
      sprintf(Q->name, "(%.*lf,%.*lf)", Q->xy->round, Q->xy->pos[i].x, Q->xy->round, Q->xy->pos[i].y);
    }
  }
  return Q->name;
}


graph * GenQueryGraph(query * Q)
/*
  Génère et renvoie le graphe correspondant à une requête,
  en utilisant ou non le mode -fast comme spécifié dans la requête.
*/
{
  QueryInit(Q);

  graph * G = new_graph(Q->n);
  G->sym = false;

  if (Q->fast) { // mode -fast
    DegreesZero(G);
    hm_memset(G->L, 0, G->n); // pour le bon fonctionnement de REALLOC()
    NALLOC0(int, dAlloc, G->n); // espace alloué pour chaque sommet

    query_edge_data qeData = {};
    while (QueryEdge(Q, &qeData)) {
      CheckAlloc(&dAlloc[Q->i], G->d[Q->i], &G->L[Q->i]);
      AddArc(G, Q->i, Q->j);
    }
    QueryReinit(Q, &qeData);

    free(dAlloc);
    for (int i = 0; i < G->n; ++i) {
      REALLOC(G->L[i], G->d[i]);
    }

  } else { // mode normal
    NALLOC(int, counts, G->n);
    for (int i = 0; i < Q->n; ++i) {
      G->d[i] = 0;
      for (int j = Q->directed ? 0 : i; j < Q->n; ++j) {
        counts[j] = QueryAdj(Q, i, j);
        G->d[i] += counts[j];
      }
      ALLOC(G->L[i], G->d[i]);
      G->d[i] = 0;
      for (int j = Q->directed ? 0 : i; j < Q->n; ++j) {
        while (counts[j] > 0) {
          AddArc(G, i, j);
          --counts[j];
        }
      }
    }
    free(counts);
  }

  if (!Q->directed) {
    MakeGraphSym(G); // nécessaire pour certains algorithmes et opérations
  }

  return G;
}


void MakeQueryStored(query * Q)
/*
  Utilise GenQueryGraph(Q) pour faire une requête stored. C'est utile
  notamment pour -store, -prop et -test.
*/
{
  if (Q->methods == stored) {
    return;
  }
  graph * G;
  if (Q->G != NULL) {
    G = Q->G; // certains graphes, notamment "load", ont déjà calculé G, dans ce cas on ne fait que le reprendre
    ++G->refs;
  } else {
    G = GenQueryGraph(Q);
  }

  query * Q2 = new_query();
  Q2->gName = StrDup(Q->gName);
  Q2->seed = Q->seed;
  Q2->inheritedSeed = false;
  Q2->rng = Q->rng;
  Q2->auxRng = Q->auxRng;
  Q2->id = Q->id;
  Q2->directed = Q->directed;
  Q2->n = Q->n;
  if (Q->xy != NULL) {
    Q2->xy = clone_query_xy(Q->xy, Q->n);
  }

  swap(Q, Q2);

  ALLOC(Q->param.Q, 1);
  Q->param.Q[0] = Q2; // sert pour QUERY_NAME
  Q->param.QLen = 1;

  Q->methods = stored;
  Q->fast = true;
  Q->G = G;
  QueryInit(Q);
}
