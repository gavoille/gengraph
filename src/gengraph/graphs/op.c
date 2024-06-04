#include "common.h"
#include "../util/misc.h"
#include "../algos/algos.h"


int op_not_wl(query * Q)
{
  if (Q->code == QUERY_ADJ) {
    opaux_unary_samev(Q);
    RET_a(Q->a == 0 ? 1 : 0);
  }
  return opaux_unary_samev(Q);
}

int op_not(query * Q)
{
  if (Q->code == QUERY_ADJ && Q->i == Q->j) {
    RET_a(0);
  }
  return op_not_wl(Q);
}


static int LoopHelper(query * Q, bool noloop)
{
  switch (Q->code) {
  case QUERY_ADJ:
    opaux_unary_samev(Q);
    RET_a(Q->i == Q->j ? (noloop ? 0 : 1) : Q->a);
  case QUERY_GRAPH: {
    opaux(Q);
    query * subQ = Q->param.Q[0];
    Q->G = new_graph(Q->n);
    Q->G->sym = subQ->G->sym;
    for (int i = 0; i < Q->n; ++i) {
      ALLOC(Q->G->L[i], subQ->G->d[i] + 1);
      bool loopIsPresent = false;
      int a = 0;
      for (int subA = 0; subA < subQ->G->d[i]; ++subA) {
        Q->G->L[i][a] = subQ->G->L[i][a];
        if (subQ->G->L[i][subA] == i) {
          loopIsPresent = true;
          if (noloop) {
            --a;
          }
        }
        ++a;
      }
      if (!noloop && !loopIsPresent) {
        Q->G->L[i][a] = i;
        ++a;
      }
      Q->G->d[i] = a;
      REALLOC(Q->G->L[i], a);
    }
    free_graph(subQ->G), subQ->G = NULL;
  }
  }
  return opaux_unary_samev(Q);
}

int op_loop(query * Q)
{ return LoopHelper(Q, false); }

int op_noloop(query * Q)
{ return LoopHelper(Q, true); }


static bool DelEKeepEdge(query * Q, int i, int j)
{
  struct optim {
    uint64_t threshold;
    long lastEdge;
  }; // copie de la structure plus bas

  struct optim * optim = Q->data;
  int const n = Q->n;
  if (!Q->directed && i > j) SWAP(i, j);
  long const curEdge = Q->directed ? i * n + j :
      n * (n + 1) / 2 - (n - i) * (n - i + 1) / 2 - i + j;
  RandomChangePos(&Q->rng, Q->seed, optim->lastEdge + 1, curEdge);
  optim->lastEdge = curEdge;
  return RAND_r(&Q->rng) >= optim->threshold;
}

int op_del_e(query * Q)
{
  struct optim {
    uint64_t threshold; // seuil à partir duquel l'arête est conservée
    long lastEdge;      // numéro de la dernière arête calculée
  }; // structure copiée ci-dessus

  switch (Q->code) {
  case QUERY_INIT:
    INIT_OPTIM(.threshold = Q->param.d[0] * (UINT32_MAX + 1.), .lastEdge = -1);
    break;

  case QUERY_ADJ: {
    opaux_unary_samev(Q);
    RET_a(DelEKeepEdge(Q, Q->i, Q->j) && Q->a);
  }

  case QUERY_GRAPH: {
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
        if (DelEKeepEdge(Q, i, j)) {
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
  query * subQ = Q->param.Q[0];

  switch (Q->code) {
  case QUERY_INIT: {
    if (opaux(Q) != 0) return 1;
    double p = Q->param.d[0];
    NALLOC(int, vAssoc, subQ->n); // numéro du sommet associé dans le graphe absorbé
    if (p >= 0) {
      uint64_t const thresh = p * (UINT32_MAX + 1.);
      int i, j = 0;
      for (i = 0; i < subQ->n; ++i) {
        if (pcg32_random_r(&Q->rng) >= thresh) {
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


int op_half(query * Q)
{
  switch (Q->code) {
  case QUERY_ADJ:
    if (Q->i > Q->j) {
      RET_a(0);
    }
    break;

  case QUERY_GRAPH:
    if (opaux(Q) != 0) return 1;
    Q->G = Q->param.Q[0]->G;
    Q->G->sym = false;
    for (int i = 0; i < Q->G->n; ++i) {
      int d = 0;
      for (int a = 0; a < Q->G->d[i]; ++a) {
        if (Q->G->L[i][a] >= i) {
          ++d;
        }
      }
      NALLOC(int, L, d);
      d = 0;
      for (int a = 0; a < Q->G->d[i]; ++a) {
        int j = Q->G->L[i][a];
        if (j >= i) {
          L[d] = j;
          ++d;
        }
      }
      free(Q->G->L[i]);
      Q->G->L[i] = L;
      Q->G->d[i] = d;
    }
    return 0;

  case QUERY_END:
    Q->param.Q[0]->G = NULL;
    break;
  }

  return opaux_unary_samev(Q);
}


int op_transpose(query * Q)
{
  query * subQ = Q->param.Q[0];

  switch (Q->code) {
  case QUERY_ADJ: {
    subQ->i = Q->j, subQ->j = Q->i;
    QueryCall(subQ, ADJ);
    RET_a(subQ->a);
  }

  case QUERY_GRAPH: {
    if (opaux(Q) != 0) return 1;
    int const n = subQ->G->n;
    graph * G = new_graph(n);
    G->sym = subQ->G->sym;
    DegreesZero(G);
    for (int i = 0; i < n; ++i) {
      for (int a = 0; a < subQ->G->d[i]; ++a) {
        int j = subQ->G->L[i][a];
        ++G->d[j];
      }
    }
    for (int i = 0; i < n; ++i) {
      ALLOC(G->L[i], G->d[i]);
      G->d[i] = 0;
    }
    for (int i = 0; i < n; ++i) {
      for (int a = 0; a < subQ->G->d[i]; ++a) {
        AddArc(G, subQ->G->L[i][a], i);
      }
    }
    Q->G = G;
    return 0;
  }
  }

  return opaux_unary_samev(Q);
}


int op_simplify(query * Q)
{
  if (Q->code == QUERY_INIT) {
    opaux_nomatrix_init(Q);

    query * subQ = Q->param.Q[0];
    Q->G = SimplifiedGraph(subQ->G, Q->loop != 0);

    free_graph(subQ->G), subQ->G = NULL;
  }

  return loaded(Q);
}


int op_subdiv(query * Q)
{
  if (Q->code == QUERY_INIT) {
    opaux_nomatrix_init(Q);

    query * subQ = Q->param.Q[0];
    int n = Q->param.i[0];
    if (n < 0) n = -n * CountEdges(subQ->G);
    Q->G = Subdivision(subQ->G, n, Q->variant); // Q->variant=0 par défaut

    free_graph(subQ->G), subQ->G = NULL;
  }

  return loaded(Q);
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
