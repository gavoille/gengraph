#include "algos.h"
#include "../graph.h"


static bool MaxFlow_SearchForPath(graph const * G, transposed_info H, double * * flow, edge_pos prevE[G->n], int queue[G->n],
  int s, int t)
/*
  Recherche un chemin améliorant pour faire un flot maximum. Renvoie
  true ssi trouvé. Stocke le résultat dans prevE. Ne modifie pas flow.

  Conformément à l'algorithme d'Edmonds-Karp, on fait un parcours en
  largeur en prenant en compte les arêtes dans le sens inverse.
*/
{
  for (int i = 0; i < G->n; ++i) {
    prevE[i].i = -1;
  }
  int queueBegin = 0, queueEnd = 1;
  queue[0] = s;
  while (queueBegin < queueEnd) {
    int u = queue[queueBegin];
    for (int a = 0; a < G->d[u]; ++a) {
      int v = G->L[u][a];
      if (prevE[v].i < 0 && G->W[u][a] > flow[u][a]) {
        prevE[v] = (edge_pos){ u, a };
        if (v == t) {
          return true;
        }
        queue[queueEnd] = v;
        ++queueEnd;
      }
    }
    for (int a = 0; a < H.d[u]; ++a) {
      int v = H.L[u][a].i;
      if (prevE[v].i < 0 && flow[H.L[u][a].i][H.L[u][a].a] > 0.) {
        prevE[v] = H.L[u][a];
        if (v == t) {
          return true;
        }
        queue[queueEnd] = v;
        ++queueEnd;
      }
    }
    ++queueBegin;
  }
  return false;
}

static void MaxFlow_ImproveFlow(graph const * G, double * * flow, edge_pos const * prevE, int s, int t)
/* Utilise le chemin stocké dans prevE pour améliorer le flot. */
{
  double amount = INFINITY;
  int u = t;
  while (u != s) {
    int i = prevE[u].i, a = prevE[u].a;
    int v = i;
    if (v != u) { // sens normal
      amount = fmin(amount, G->W[i][a] - flow[i][a]);
    } else { // sens inverse
      v = G->L[i][a];
      amount = fmin(amount, flow[i][a]);
    }
    u = v;
  }

  u = t;
  while (u != s) {
    int i = prevE[u].i, a = prevE[u].a;
    int v = i;
    if (v != u) {
      flow[i][a] += amount;
    } else {
      v = G->L[i][a];
      flow[i][a] -= amount;
    }
    u = v;
  }
}

double * * MaxFlow(graph const * G, int s, int t)
/*
  Renvoie l'usage de chaque arc pour un flot maximum allant du sommet s
  au sommet t. Les capacités des arcs doivent être stockées dans G->W.
  Le résultat est alloué sur le tas et doit être désalloué avec FREE2().

  Pour connaitre la valeur du flot, il faut faire la somme du tableau
  résultat[s].
*/
{
  assert(G->W != NULL);

  transposed_info H = TransposedGraph(G);

  NALLOC(double *, flow, G->n);
  for (int i = 0; i < G->n; ++i) {
    ALLOC0(flow[i], G->d[i]);
  }

  NALLOC(edge_pos, prevE, G->n);
  NALLOC(int, queue, G->n);
  while (MaxFlow_SearchForPath(G, H, flow, prevE, queue, s, t)) {
    MaxFlow_ImproveFlow(G, flow, prevE, s, t);
  }
  free(prevE);
  free(queue);

  free(H.d);
  FREE2(H.L, G->n);

  return flow;
}
