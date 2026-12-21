/*
 * Opération arbre couvrant de poids minimum (minimum spanning tree).
 * Utilise l'algorithme de Prim.
 * https://fr.wikipedia.org/w/index.php?title=Algorithme_de_Prim&oldid=241635806#Pseudo-code
 */


#include "common.h"
#include "../comput/query.h"
#include "../comput/priority_queue.h"
#include "../xy.h"


// Données du calcul de l'arbre couvrant de poids minimum
typedef struct {
  query * Q, * subQ; // le graphe résultat et le graphe à couvrir
  PriorityQueue(int) pq; // file à priorité de l'algorithme de Prim
  int * indicesInPQ; // positions des sommets dans le tableau interne de la file (-1 si plus dans la file)
  double * cost; // coût de chaque sommet pour être mis dans l'arbre (poids de l'arête prise)
  int * parent; // prédécesseur de chaque sommet (1-orientation pour faire l'arbre)
} mst_data;


static void VisitEdge(int i, int j, mst_data * data)
/*
  Visite l'arête (i, j). j n'est pas pris ou pas pris de façon optimale
  seulement s'il est encore dans la file. Le coût de l'arête est
  exploité, on met à jour la file à priorité.
*/
{
  data->Q->i = i;
  data->Q->j = j;
  double cost = dist_ij(data->Q);
  if (data->indicesInPQ[j] >= 0 && cost < data->cost[j]) {
    data->parent[j] = i;
    data->cost[j] = cost;
    PQ_Upgrade(&data->pq, data->indicesInPQ[j], j);
  }
}

static void VisitVertex(int v, mst_data * data)
/* Visite le sommet v avec respect du mode fast. */
{
  if (data->subQ->fast) {
    QueryList(data->subQ, v);
    int d = data->subQ->d;
    int * L = data->subQ->L;
    for (int a = 0; a < d; ++a) {
      VisitEdge(v, L[a], data);
    }
    free(L);
  } else {
    int const n = data->Q->n;
    for (int u = 0; u < v; ++u) {
      if (QueryAdj(data->subQ, u, v) != 0) {
        VisitEdge(v, u, data);
      }
    }
    for (int u = v + 1; u < n; ++u) {
      if (QueryAdj(data->subQ, v, u) != 0) {
        VisitEdge(v, u, data);
      }
    }
  }
}


int op_mst(query * Q)
{
  switch (Q->code) {
  case QUERY_INIT: {
    query * subQ = Q->param.Q[0];
    subQ->directed = false;
    QueryInit(subQ);
    Q->n = subQ->n;
    if (Q->xy == NULL && subQ->xy != NULL) {
      // comme dans opaux_unary_samev(Q)
      Q->xy = new_query_xy();
      Q->xy->xyMain.type = XY_INHERIT;
      ALLOC(Q->xy->xyMain.param.i, 1);
      Q->xy->xyMain.param.i[0] = 0;
    }
    InitXY(Q);

    NEW_REP(Q, 1, rep);
    hm_memset(rep, -1, Q->n);
    NALLOCZ(int, indicesInPQ, Q->n, _i);
    NALLOCZ(double, costs, Q->n, INFINITY);
    mst_data data = {
      .Q = Q,
      .subQ = subQ,
      .pq = new_PQIntIC(&(pq_extra_ic){ .indices = indicesInPQ, .costs = costs }),
      .indicesInPQ = indicesInPQ,
      .cost = costs,
      .parent = (void *)rep,
    };

    data.pq.queue.len = data.pq.queue.capac = Q->n;
    ALLOCZ(data.pq.queue.data, Q->n, _i); // on commence en mettant tous les sommets dans la file
    while (!PQ_Empty(&data.pq)) {
      int v = PQ_Top(&data.pq);
      PQ_Pop(&data.pq);
      indicesInPQ[v] = -1;
      VisitVertex(v, &data);
    }

    free_PQ(&data.pq);
    free(indicesInPQ);
    free(costs);
    return 0;
  }
  }

  return graphaux_rep(Q, Q->data);
}
