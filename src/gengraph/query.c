#include "query.h"
#include "xy.h"
#include "algos/algos.h"


query * new_query(void)
{
  NALLOCO(query, Q, {
    .id = -1,
    .inheritedSeed = true,
    .i = -1, .j = -1,
    .n = -1, .a = -1,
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
  ALLOCZ(Q2->param.Q, Q2->param.QLen, clone_query(Q->param.Q[_i]));

  if (Q->G != NULL) {
    Q2->G = clone_graph(Q->G);
  }

  return Q2;
}

void free_query(query * Q)
{
  if (Q == NULL) return;
  free_query_xy(Q->xy);
  free(Q->param.i);
  free(Q->param.d);
  free(Q->param.s);
  for (int i = 0; i < Q->param.QLen; ++i) {
    free_query(Q->param.Q[i]);
  }
  free(Q->param.Q);
  free_graph(Q->G);
  free(Q->data);
  free(Q);
}


void InitQuery(query * Q)
/* Initialise une requête. Il ne faut alors plus modifier son paramétrage. */
{
  if (QueryCall(Q, INIT) && Q->error != GGERR_NOTHING) { // exécute l'init, vérifie code erreur
    FatalError(Q->error);
  }

  if (Q->xy != NULL && Q->xy->pos == NULL) {
    InitXY(Q); // utile pour certains algorithmes, par exemple -check bellman
  }
}


graph * GenQueryGraph(query * Q)
/*
  Génère et renvoie le graphe correspondant à une requête,
  en utilisant ou non le mode -fast comme spécifié dans la requête.

  Dans le cas où le mode -fast est utilisé, le graphe est laissé dans
  Q->G. Il est donc nécessaire de mettre Q->G à NULL avant d'utiliser
  free_query(Q) si on veut garder le graphe.

  Cette fonction n'appelle pas elle-même free_query(Q). Néanmoins,
  après son exécution, la requête est de toute façon à nettoyer par
  un appel à free_query(Q).
*/
{
  InitQuery(Q);

  graph * G;

  if (Q->genMode != GENMODE_MATRIX) { // mode -fast
    QueryCall(Q, GRAPH);
    if (Q->G == NULL) {
      FatalError(GGERR_NO_FAST_VARIANT, Q->gType, Q->gName);
    }
    G = Q->G;

  } else { // mode normal
    G = new_graph(Q->n); // résultat
    DegreesZero(G);
    memset(G->L, 0, G->n * sizeof(*G->L)); // nécessaire pour utiliser realloc et free
    NALLOC0(size_t, Lcapac, Q->n); // taille allouée pour chaque élément de G->L
    for (int i = 0; i < Q->n; ++i) {
      for (int j = Q->directed ? 0 : i; j < Q->n; ++j) {
        Q->i = i, Q->j = j;
        QueryCall(Q, ADJ);
        if (Q->a != 0) {
          if (G->d[i] >= Lcapac[i]) {
            Lcapac[i] = Lcapac[i] <= 2 ? 4 : Lcapac[i] * 2;
            REALLOC(G->L[i], Lcapac[i]);
          }
          AddArc(G, i, j);
        }
      }
    }
    free(Lcapac);
    for (int i = 0; i < Q->n; ++i) {
      REALLOC(G->L[i], G->d[i]);
    }
  }

  if (!Q->directed) MakeGraphSym(Q->G); // nécessaire pour certains algorithmes et opérations

  QueryCall(Q, END); // effectue les désallocations spécifiques

  return G;
}


void MakeQueryLoaded(query * Q)
/*
  Utilise GenQueryGraph(Q) pour faire une requête loaded. C'est utile
  notamment pour -gen, -prop et -test.
*/
{
  if (Q->adj == loaded) return;
  graph * G = GenQueryGraph(Q);
  query * Q2 = new_query();
  Q2->gName = Q->gName;
  Q2->gType = Q->gType;
  Q2->seed = Q->seed;
  Q2->id = Q->id;
  Q2->directed = Q->directed;
  Q2->n = Q->n;
  SWAP(*Q, *Q2);
  Q2->G = NULL;
  free_query(Q2);
  Q->adj = loaded;
  Q->loop = 1;
  Q->G = G;
}
