#include "common.h"
#include "../util/misc.h"
#include "../util/query.h"


int op_star(query * Q)
{
  query * subQ = Q->param.Q[0];
  int n = Q->param.i[0];

  switch (Q->code) {
  case QUERY_INIT:
    if (opaux(Q) != 0) return 1;
    if (n <= 0) {
      Q->n = subQ->n * (-n + 1);
    } else {
      Q->n = subQ->n + n;
      NALLOC(int, parents, n);
      for (int i = 0; i < n; ++i) {
        parents[i] = randomu_r(&Q->rng, subQ->n);
      }
      Q->data = parents;
    }
    return 0;

  case QUERY_ADJ: {
    int * parents = Q->data;
    if (Q->i < subQ->n && Q->j < subQ->n) {
      RET_a(QueryAdj(subQ, Q->i, Q->j));
    } else if (Q->i >= subQ->n) {
      RET_a(false);
    } else {
      RET_a(n <= 0 ? (Q->j - subQ->n) / -n == Q->i :
          parents[Q->j - subQ->n] == Q->i);
    }
  }

  /*case QUERY_GRAPH:
    if (opaux(Q) != 0) return 1;
    Q->G = new_graph(Q->n);
    Q->G->sym = false;
    for (int i = 0; i < subQ->n; ++i) {
      Q->G->d[i] = subQ->G->d[i];
    }
    if (n <= 0) {
      for (int i = 0; i < subQ->n; ++i) {
        Q->G->d[i] += -n;
      }
    } else {
      int * parents = Q->data;
      for (int i = 0; i < n; ++i) {
        ++Q->G->d[parents[i]];
      }
    }
    for (int i = 0; i < subQ->n; ++i) {
      ALLOC(Q->G->L[i], Q->G->d[i]);
      memcpy(Q->G->L[i], subQ->G->L[i], subQ->G->d[i] * sizeof(*Q->G->L[i]));
    }
    if (n <= 0) {
      for (int i = 0; i < subQ->n; ++i) {
        for (int count = 0; count < -n; ++count) {
          Q->G->L[i][subQ->G->d[i] + count] = subQ->n + i * -n + count;
        }
      }
    } else {
      int * parents = Q->data;
      NALLOC(int, d, subQ->n);
      memcpy(d, subQ->G->d, subQ->n * sizeof(*d));
      for (int i = 0; i < n; ++i) {
        int parent = parents[i];
        Q->G->L[parent][d[parent]] = subQ->n + i;
        ++d[parent];
      }
      free(d);
    }
    memset(Q->G->d + subQ->n, 0, (Q->n - subQ->n) * sizeof(*Q->G->d));
    free_graph(subQ->G), subQ->G = NULL;
    return 0;*/

  case QUERY_NAME:
    if (Q->i < subQ->n) {
      return NameOrNumber(Q->name, subQ, Q->i);
    } else {
      int * parents = Q->data,
        parent = n <= 0 ? (Q->i - subQ->n) / -n : parents[Q->i - subQ->n];
      NameOrNumber(subQ->name, subQ, parent);
      sprintf(Q->name, "+%s", subQ->name);
      return 0;
    }

  case QUERY_END:
    return opaux(Q);
  }

  return 1;
}


int op_apex(query * Q)
{
  query * subQ = Q->param.Q[0];
  int n = Q->param.i[0];

  switch (Q->code) {
  case QUERY_INIT:
    if (opaux(Q) != 0) return 1;
    RET_n(subQ->n + abs(n));

  case QUERY_ADJ:
    if (Q->i < subQ->n && Q->j < subQ->n) {
      RET_a(QueryAdj(subQ, Q->i, Q->j));
    } else if (Q->i >= subQ->n && Q->j >= subQ->n) {
      RET_a(n > 0 && Q->i < Q->j);
    } else if (Q->i < subQ->n && Q->j >= subQ->n) {
      RET_a(true);
    }
    RET_a(false);

  case QUERY_LIST: {
    int nApex = abs(n);
    if (Q->i < subQ->n) { // sommet du graphe opérande
      if (QueryList(subQ, Q->i) != 0) return 1;
      Q->d = subQ->d + nApex;
      Q->L = subQ->L;
      REALLOC(Q->L, Q->d);
      for (int j = 0; j < nApex; ++j) {
        Q->L[subQ->d + j] = subQ->n + j;
      }
    } else { // sommet rajouté
      Q->L = NULL;
      Q->d = 0;
      if (!Q->directed) {
        REALLOC(Q->L, Q->d + subQ->n);
        for (int j = 0; j < subQ->n; ++j) {
          Q->L[j] = j;
        }
        Q->d += subQ->n;
      }
      if (n < 0) {
        // on met tous les sommets rajoutés dans une clique non orientée
        REALLOC(Q->L, Q->d + nApex - 1);
        for (int j = subQ->n; j < Q->i; ++j) {
          Q->L[Q->d + j - subQ->n] = j;
        }
        for (int j = Q->i + 1; j < Q->n; ++j) {
          Q->L[Q->d + j - subQ->n - 1] = j;
        }
        Q->d += nApex - 1;
      }
    }
    return 0;
  }

  case QUERY_NAME:
    if (Q->i < subQ->n) {
      return NameOrNumber(Q->name, subQ, Q->i);
    } else {
      sprintf(Q->name, "+%d", Q->i - subQ->n);
      return 0;
    }

  case QUERY_END:
    return opaux(Q);
  }

  return 1;
}


int op_blowup(query * Q)
{
  query * subQ = Q->param.Q[0];
  int r = Q->param.i[0];

  switch (Q->code) {
  case QUERY_INIT:
    if (r < 0) RET_error(GGERR_INVALID_PARAMETER);
    if (opaux(Q) != 0) return 1;
    RET_n(subQ->n * r);

  case QUERY_ADJ:
    RET_a(QueryAdj(subQ, Q->i / r, Q->j / r));

  case QUERY_LIST:
    if (QueryList(subQ, Q->i / r) != 0) return 1;
    Q->d = subQ->d * r;
    ALLOC(Q->L, Q->d);
    for (int subA = 0; subA < subQ->d; ++subA) {
      int a = subA * r, j = subQ->L[subA] * r;
      for (int k = 0; k < r; ++k) {
        Q->L[a + k] = j + k;
      }
    }
    free(subQ->L);
    return 0;

  case QUERY_NAME:
    NameOrNumber(Q->name, subQ, Q->i / r);
    sprintf(Q->name + strlen(Q->name), ".%i", Q->i % r);
    return 0;

  case QUERY_END:
    return opaux(Q);
  }

  return 1;
}
