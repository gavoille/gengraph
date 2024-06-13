#include "common.h"
#include "../util/misc.h"
#include "../util/query.h"
#include "../algos/algos.h"


int VertexAssocAux(query * Q)
/*
  Prend en charge les opérations supprimant des sommets (-op del-v) ou changeant leurs
  numéros (-op permute). Le numéro de chaque sommet du résultat dans le graphe
  d'origine est donné par le tableau vAssoc.
*/
{
  query * subQ = Q->param.Q[0];

  switch (Q->code) {
  case QUERY_ADJ: {
    int * vAssoc = Q->data;
    subQ->i = vAssoc[Q->i];
    subQ->j = vAssoc[Q->j];
    QueryCall(subQ, ADJ);
    RET_a(subQ->a);
  }

  case QUERY_GRAPH: {
    if (opaux(Q) != 0) return 1;
    int * vAssoc = Q->data;
    NALLOC(int, vAssocInv, subQ->n);
    memset(vAssocInv, -1, subQ->n * sizeof(*vAssocInv));
    for (int i = 0; i < Q->n; ++i) {
      vAssocInv[vAssoc[i]] = i;
    }
    Q->G = new_graph(Q->n);
    for (int i = 0; i < Q->n; ++i) {
      int const subI = vAssoc[i], subD = subQ->G->d[subI];
      ALLOC(Q->G->L[i], subD);
      Q->G->d[i] = 0;
      for (int subA = 0; subA < subD; ++subA) {
        int j = vAssocInv[subQ->G->L[subI][subA]];
        if (j >= 0) {
          AddArc(Q->G, i, j);
        }
      }
      REALLOC(Q->G->L[i], Q->G->d[i]);
    }
    free(vAssocInv);
    free_graph(subQ->G), subQ->G = NULL;
    return 0;
  }

  case QUERY_NAME: {
    int * vAssoc = Q->data;
    subQ->i = vAssoc[Q->i];
    if (QueryCall(subQ, NAME) == 0) {
      strcpy(Q->name, subQ->name);
      return 0;
    }
    return 1;
  }

  case QUERY_END:
    return opaux(Q);
  }

  return 1;
}


int op_del_e(query * Q)
{
  struct optim {
    uint64_t threshold; // seuil à partir duquel l'arête est conservée
    long lastEdge;      // numéro de la dernière arête calculée
  };

  switch (Q->code) {
  case QUERY_INIT:
    INIT_OPTIM(.threshold = Q->param.d[0] * (UINT32_MAX + 1.), .lastEdge = -1);
    break;

  case QUERY_ADJ: {
    struct optim * optim = Q->data;
    opaux_unary_samev(Q);
    QueryRandomChangePos(Q, Q->i, Q->j, &optim->lastEdge, 1);
    RET_a(RAND_r(&Q->rng) >= optim->threshold && Q->a);
  }

  case QUERY_GRAPH: {
    struct optim * optim = Q->data;
    if (opaux(Q) != 0) return 1;
    graph * subG = Q->param.Q[0]->G,
      * G = new_graph(subG->n);
    if (Q->directed && subG->sym) {
      MakeGraphAsym(subG);
    }
    G->sym = false;
    for (int i = 0; i < G->n; ++i) {
      ALLOC(G->L[i], subG->d[i]);
      G->d[i] = 0;
      for (int a = 0; a < subG->d[i]; ++a) {
        int j = subG->L[i][a];
        QueryRandomChangePos(Q, i, j, &optim->lastEdge, 1);
        if (RAND_r(&Q->rng) >= optim->threshold) {
          AddArc(G, i, j);
        }
      }
      REALLOC(G->L[i], G->d[i]);
    }
    free_graph(subG), Q->param.Q[0]->G = NULL;
    Q->G = G;
    return 0;
  }
  }

  return opaux_unary_samev(Q);
}


int op_del_v(query * Q)
{
  if (Q->code == QUERY_INIT) {
    if (opaux(Q) != 0) return 1;
    query * subQ = Q->param.Q[0];
    double p = Q->param.d[0];
    NALLOC(int, vAssoc, subQ->n); // numéro du sommet associé dans le graphe absorbé
    if (p >= 0) {
      uint64_t const thresh = p * (UINT32_MAX + 1.);
      int i, j = 0;
      for (i = 0; i < subQ->n; ++i) {
        if (RAND_r(&Q->rng) >= thresh) {
          vAssoc[j] = i;
          ++j;
        }
      }
      Q->n = j;
    } else {
      int r = min(-(int)p, subQ->n);
      for (int i = 0; i < subQ->n; ++i) {
        vAssoc[i] = i;
      }
      for (int i = 0; i < r; ++i){
        int j = randomu_r(&Q->rng, subQ->n - i); // un peu comme Permute()
        SWAP(vAssoc[subQ->n - 1 - i], vAssoc[j]);
      }
      Q->n = subQ->n - r;
    }
    REALLOC(vAssoc, Q->n);
    Q->data = vAssoc;
  }

  return VertexAssocAux(Q);
}


int op_permute(query * Q)
{
  if (Q->code == QUERY_INIT) {
    if (opaux(Q) != 0) return 1;
    Q->n = Q->param.Q[0]->n;
    NALLOC(int, vAssoc, Q->n);
    for (int i = 0; i < Q->n; ++i) {
      vAssoc[i] = i;
    }
    PermuteR(&Q->rng, vAssoc, Q->n);
    Q->data = vAssoc;
  }

  return VertexAssocAux(Q);
}


int op_prune(query * Q)
{
  if (Q->code == QUERY_INIT) {
    opaux_nomatrix_init(Q);

    query * subQ = Q->param.Q[0];
    int k = Q->param.i[0];
    int * T = Prune(subQ->G, &k, 1); // T[0..k[ = liste des sommets à supprimer
    Q->G = ExtractSubgraph(subQ->G, T, k, GRAPH_EXCLUSIVE);
    free(T);
    if (Q->G == NULL) Q->G = new_graph(0);

    free_graph(subQ->G), subQ->G = NULL;
  }

  return loaded(Q);
}
