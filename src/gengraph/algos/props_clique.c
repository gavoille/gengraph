#include "algos.h"
#include "../comput/conv.h"


typedef struct {
  graph const * G;
  int * R, * P, * X; // tableaux de sommets terminés par -1 : R clique, P candidats, X traités
  void (* callback)(void * arg, int Rz, int const * R);
  void * callbackArg;
} maximal_cliques_data;

static int MaximalCliquesAux_ArraySize(int T[])
{
  int z = 0;
  while (T[z] >= 0) {
    ++z;
  }
  return z;
}

static int * MaximalCliquesAux_UnionOfSortedInts(int const L1[], int L2z, int const L2[L2z])
/* Fournit l'union de L1 et L2, triés, avec L1 terminé par -1. */
{
  int i1 = 0, i2 = 0, j = 0;
  NALLOC(int, T, L2z + 1);
  while (L1[i1] >= 0 && i2 < L2z) {
    if (L1[i1] < L2[i2]) {
      ++i1;
    } else if (L1[i1] > L2[i2]) {
      ++i2;
    } else {
      T[j] = L1[i1];
      ++i1, ++i2, ++j;
    }
  }
  T[j] = -1;
  REALLOC(T, j + 1);
  return T;
}

static void MaximalCliquesAux_Recurs(maximal_cliques_data * data)
{
  graph const * G = data->G;
  int * R = data->R, * P = data->P, * initialP = P, * X = data->X;
  int Rz = MaximalCliquesAux_ArraySize(R), Xz = MaximalCliquesAux_ArraySize(X), XAlloc = Xz + 1;
  if (*P < 0 && *X < 0) {
    data->callback(data->callbackArg, Rz, R);
  } else {
    R[Rz + 1] = -1;
    int u = *P < 0 ? *X : *P; // TODO : ce pivot devrait être calculé plus intelligemment...
    int a = 0;
    for (; *P >= 0; ++P) {
      if (a < G->d[u] && G->L[u][a] == *P) {
        ++a;
      } else {
        int v = *P;
        R[Rz] = v;
        data->P = MaximalCliquesAux_UnionOfSortedInts(P, G->d[v], G->L[v]),
        data->X = MaximalCliquesAux_UnionOfSortedInts(X, G->d[v], G->L[v]);
        MaximalCliquesAux_Recurs(data);
        R[Rz] = -1;
        X[Xz] = v;
        ++Xz;
        if (Xz >= XAlloc) {
          XAlloc *= 2;
          REALLOC(X, XAlloc);
        }
        X[Xz] = -1;
      }
    }
  }
  free(initialP);
  free(X);
}

void MaximalCliques(graph * G, void (* callback)(void * arg, int Rz, int const * R), void * callbackArg)
/*
  Appelle callback() avec toutes les cliques maximales de G, trouvées à l'aide de l'algorithme de Bron–Kerbosch.
  https://fr.wikipedia.org/w/index.php?title=Algorithme_de_Bron-Kerbosch&oldid=205705510
*/
{
  assert(G->sym && G->sort);
  NALLOC(int, R, G->n + 1);
  NALLOCZ(int, P, G->n + 1, _i);
  NALLOC(int, X, 1);
  R[0] = X[0] = P[G->n] = -1;
  maximal_cliques_data data_ = { G, R, P, X, callback, callbackArg }, * data = &data_;
  // TODO : coder l'optimisation consistant à parcourir les nœuds dans l'ordre de dégénérescence en premier lieu
  MaximalCliquesAux_Recurs(data);
  free(R);
}


typedef struct {
  int const n; // ordre du graphe
  bool * M; // matrice d'adjacence
  int Cz, * C; // plus grande clique trouvée
} maximum_clique_data;

static bool MaximumCliqueAux_TestAdd(int n, bool const M[n][n], int z, int const L[z], int u)
/* Teste si le sommet u est connecté à tous les sommets de L. */
{
  for (int j = 0; j < z; ++j) {
    if (!M[u][L[j]]) {
      return false;
    }
  }
  return true;
}

static void MaximumCliqueAux_BruteForce(maximum_clique_data * data, int z, int L[], int u)
/* Cherche une clique par force brute en partant de la clique L et du sommet u. */
{
  if (z > data->Cz) {
    data->Cz = z;
    memcpy(data->C, L, z * sizeof(*L));
  }
  int const n2 = data->n + z;
  for (; u < n2 - data->Cz; ++u) {
    if (MaximumCliqueAux_TestAdd(data->n, (void *)data->M, z, L, u)) {
      L[z] = u;
      MaximumCliqueAux_BruteForce(data, z + 1, L, u + 1);
    }
  }
}

int * MaximumClique(graph const * G)
/* Renvoie une clique maximum sous la forme d'une liste de numéros de sommets terminée par -1. */
{
  maximum_clique_data data_ = { .n = G->n, .M = Graph2Matrix(G) }, * data = &data_;
  bool (* M)[G->n] = (void *)data->M;
  for (int u = 0; u < G->n; ++u) { // rend la matrice symétrique
    for (int v = u + 1; v < G->n; ++v) {
      if (M[u][v] || M[v][u]) {
        M[u][v] = M[v][u] = true;
      }
    }
  }
  NALLOC(int, C, G->n * 2);
  data->C = C;
  MaximumCliqueAux_BruteForce(data, 0, C + G->n, 0);
  free(M);
  REALLOC(C, data->Cz + 1);
  C[data->Cz] = -1;
  return C;
}
