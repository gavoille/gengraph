#include "common.h"
#include "../algos/algos.h"


static int * AddToIntArray(int * tab, int * size, int * alloc, int value)
/*
  Ajoute au tableau tab de longueur *size et de longueur allouée *alloc
  la valeur value, en prenant soin d'allouer de l'espace si nécessaire.
  Renvoie le tableau tab, dont l'adresse a potentiellement changé.
*/
{
  if (*size >= *alloc) {
    *alloc = max(2, *alloc * 2);
    REALLOC(tab, *alloc);
  }
  tab[*size] = value;
  ++*size;
  return tab;
}

static void CopyIntsWithoutValue(int * dest, int * src, int size, int value)
/*
  Copy src de taille size dans dest en omettant une fois la valeur value,
  supposée présente dans src.
*/
{
  int pos = 0;
  while (src[pos] != value) ++pos;
  memcpy(dest, src, pos * sizeof(*src));
  memcpy(dest + pos, src + pos + 1, (size - pos - 1) * sizeof(*src));
}

int op_linegraph(query * Q)
{
  struct edge_list {
    int nbEdges;
    int * edges;
  };
  struct optim {
    couple * lineNodes; // extrémités de chaque nœud-ligne
    struct edge_list * incident; // numéros des nœuds-lignes incidents à chaque sommet
  };

  query * subQ = Q->param.Q[0];

  switch (Q->code) {
  case QUERY_INIT: {
    if (opaux(Q) != 0) return 1;
    Q->n = 0;
    size_t lineNodesAlloc = 4; // taille allouée pour lineNodes
    NALLOC(couple, lineNodes, lineNodesAlloc);
    NALLOC0(int, incidentAlloc, subQ->n); // taille allouée pour incident[i].edges
    NALLOC0(struct edge_list, incident, subQ->n);
    query_edge_data qe_data = {};
    while (QueryEdge(subQ, &qe_data)) {
      // on rajoute le nœud-ligne dans la liste des incidents à subQ->i
      incident[subQ->i].edges = AddToIntArray(incident[subQ->i].edges,
          &incident[subQ->i].nbEdges, &incidentAlloc[subQ->i], Q->n);
      if (!Q->directed) {
        // on rajoute le nœud-ligne dans la liste des incidents à subQ->j
        incident[subQ->j].edges = AddToIntArray(incident[subQ->j].edges,
            &incident[subQ->j].nbEdges, &incidentAlloc[subQ->j], Q->n);
      }
      // on rajoute le nœud-ligne dans la liste des nœuds-lignes
      if (Q->n >= lineNodesAlloc) {
        lineNodesAlloc *= 2;
        REALLOC(lineNodes, lineNodesAlloc);
      }
      lineNodes[Q->n] = (couple){ subQ->i, subQ->j };
      ++Q->n;
    }
    REALLOC(lineNodes, Q->n);
    free(incidentAlloc);
    INIT_OPTIM(.lineNodes = lineNodes, .incident = incident);
    return 0;
  }

  case QUERY_ADJ: {
    struct optim * optim = Q->data;
    couple * lineNodes = optim->lineNodes;
    if (Q->directed || Q->i == Q->j) {
      RET_a(lineNodes[Q->i].j == lineNodes[Q->j].i);
    } else {
      for (int i = 0; i < 4; ++i) { // teste toutes les paires
        if ((&lineNodes[Q->i].i)[i >> 1] == (&lineNodes[Q->j].i)[i & 1]) {
          RET_a(true);
        }
      }
      RET_a(false);
    }
  }

  case QUERY_LIST: {
    struct optim * optim = Q->data;
    int subI = optim->lineNodes[Q->i].i, subJ = optim->lineNodes[Q->i].j;
    if (!Q->directed) {
      Q->d = optim->incident[subI].nbEdges + optim->incident[subJ].nbEdges - 2;
      ALLOC(Q->L, Q->d);
      CopyIntsWithoutValue(Q->L,
          optim->incident[subI].edges, optim->incident[subI].nbEdges, Q->i);
      CopyIntsWithoutValue(Q->L + optim->incident[subI].nbEdges - 1,
          optim->incident[subJ].edges, optim->incident[subJ].nbEdges, Q->i);
    } else {
      Q->d = optim->incident[subJ].nbEdges;
      ALLOC(Q->L, Q->d);
      memcpy(Q->L, optim->incident[subJ].edges, optim->incident[subJ].nbEdges * sizeof(*Q->L));
    }
    return 0;
  }

  case QUERY_NAME: {
    struct optim * optim = Q->data;
    sprintf(Q->name, "(%d,%d)", optim->lineNodes[Q->i].i, optim->lineNodes[Q->i].j);
    return 0;
  }

  case QUERY_END: {
    struct optim * optim = Q->data;
    free(optim->lineNodes);
    for (int i = 0; i < subQ->n; ++i) {
      free(optim->incident[i].edges);
    }
    free(optim->incident);
    return opaux(Q);
  }
  }

  return 1;
}


int op_linegraph_root(query * Q)
{
  if (Q->code == QUERY_INIT) {
    opaux_nomatrix_init(Q);

    query * subQ = Q->param.Q[0];
    Q->G = RootOfLineGraph(subQ->G, (Q->variant & 1) == 0);
    if (Q->G == NULL) Q->G = new_graph(0);

    free_graph(subQ->G), subQ->G = NULL;
  }

  return stored(Q);
}
