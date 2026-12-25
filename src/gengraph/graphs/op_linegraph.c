#include "common.h"
#include "../graph.h"
#include "../algos/algos.h"


static void CopyIntsWithoutValue(int * dest, int * src, int size, int value)
/*
  Copy src de taille size dans dest en omettant une fois la valeur
  value, supposée présente dans src.
*/
{
  int pos = 0;
  while (src[pos] != value) ++pos;
  hm_memcpy(dest, src, pos);
  hm_memcpy(dest + pos, src + pos + 1, size - pos - 1);
}

int op_linegraph(query * Q)
{
  DeclareSlice(int);
  DeclareDynArr(int);
  DeclareDynArr(couple);
  struct optim {
    couple * lineNodes; // extrémités de chaque nœud-ligne
    Slice(int) * incident; // pour chaque sommet, les numéros des nœuds-lignes incidents
  };

  query * subQ = Q->param.Q[0];

  switch (Q->code) {
  case QUERY_INIT: {
    opaux(Q);
    Q->n = 0;
    DynArr(couple) lineNodes = {};
    NALLOC0(DynArr(int), incident, subQ->n);
    query_edge_data qeData = {};
    while (QueryEdge(subQ, &qeData)) {
      // on rajoute le nœud-ligne dans la liste des incidents à subQ->i
      dynarr_push(&incident[subQ->i], Q->n);
      if (!Q->directed && subQ->i != subQ->j) {
        // on rajoute le nœud-ligne dans la liste des incidents à subQ->j
        dynarr_push(&incident[subQ->j], Q->n);
      }
      // on rajoute le nœud-ligne dans la liste des nœuds-lignes
      dynarr_push(&lineNodes, (couple){ subQ->i, subQ->j });
      ++Q->n;
    }
    dynarr_shrink(&lineNodes);
    NALLOC0(Slice(int), incident2, subQ->n);
    for (int i = 0; i < subQ->n; ++i) {
      dynarr_shrink(&incident[i]);
      incident2[i] = slice_on(int, incident[i]);
    }
    free(incident);
    INIT_OPTIM(.lineNodes = lineNodes.data, .incident = incident2);
    return 0;
  }

  case QUERY_ADJ: {
    struct optim * optim = Q->data;
    couple * lineNodes = optim->lineNodes;
    if (Q->directed || Q->i == Q->j) {
      RET_a(lineNodes[Q->i].j == lineNodes[Q->j].i ? 1 : 0);
    }
    Q->a = 0;
    for (int i = 0; i < 4; ++i) { // teste toutes les paires
      if ((&lineNodes[Q->i].i)[i >> 1] == (&lineNodes[Q->j].i)[i & 1]) {
        ++Q->a;
      }
    }
    return 0;
  }

  case QUERY_LIST: {
    struct optim * optim = Q->data;
    int subI = optim->lineNodes[Q->i].i, subJ = optim->lineNodes[Q->i].j;
    if (Q->directed) {
      Q->d = optim->incident[subJ].len;
      ALLOC(Q->L, Q->d);
      hm_memcpy(Q->L, optim->incident[subJ].data, optim->incident[subJ].len);
    } else if (subI == subJ) {
      Q->d = optim->incident[subI].len;
      ALLOC(Q->L, Q->d);
      hm_memcpy(Q->L, optim->incident[subI].data, Q->d);
    } else {
      Q->d = optim->incident[subI].len + optim->incident[subJ].len - 2;
      ALLOC(Q->L, Q->d);
      if (Q->d > 0) {
        CopyIntsWithoutValue(Q->L,
            optim->incident[subI].data, optim->incident[subI].len, Q->i);
        CopyIntsWithoutValue(Q->L + optim->incident[subI].len - 1,
            optim->incident[subJ].data, optim->incident[subJ].len, Q->i);
      }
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
      free(optim->incident[i].data);
    }
    free(optim->incident);
    return opaux(Q);
  }
  }

  return 1;
}


int op_linegraph_root(query * Q)
{
  struct optim {
    struct stored_optim stored_optim;
    int * * assoc; // le numéro du sommet d'origine de chaque arête
  };

  switch (Q->code) {
  case QUERY_INIT: {
    if (Q->directed) {
      FatalError(GGERR_NOT_SIMPLE_UNDIRECTED_GRAPH);
    }
    opaux_stored_init(Q, true);

    query * subQ = Q->param.Q[0];
    root_graph root = RootOfLineGraph(subQ->G, Q->param.i[0] == 0);
    if (root.G == NULL) {
      Q->G = new_graph(0);
      INIT_OPTIM();
    } else {
      Q->G = root.G;
      INIT_OPTIM(.assoc = root.assoc);
    }

    free_query(subQ);
    Q->param.QLen = 0;
    break;
  }

  case QUERY_E_NAME: {
    struct optim * optim = Q->data;
    sprintf(Q->name, "%d", optim->assoc[Q->i][Q->a]);
    return 0;
  }

  case QUERY_END: {
    struct optim * optim = Q->data;
    FREE2(optim->assoc, Q->n);
    break;
  }
  }

  return stored_noname(Q);
}
