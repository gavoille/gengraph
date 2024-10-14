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

  /*case QUERY_GRAPH: {
    if (opaux(Q) != 0) return 1;
    Q->G = new_graph(Q->n);
    Q->G->sym = false;
    int nApex = abs(n);
    for (int i = 0; i < subQ->n; ++i) {
      Q->G->d[i] = subQ->G->d[i] + nApex;
      ALLOC(Q->G->L[i], Q->G->d[i]);
      memcpy(Q->G->L[i], subQ->G->L[i], subQ->G->d[i] * sizeof(*Q->G->L[i]));
      for (int j = 0; j < nApex; ++j) {
        Q->G->L[i][subQ->G->d[i] + j] = subQ->n + j;
      }
    }
    if (n < 0) {
      for (int i = 0; i < nApex; ++i) {
        int u = subQ->n + i;
        Q->G->d[u] = nApex - i - 1;
        ALLOC(Q->G->L[u], Q->G->d[u]);
        for (int j = i + 1; j < nApex; ++j) {
          Q->G->L[u][j - i - 1] = subQ->n + j;
        }
      }
    } else {
      memset(Q->G->d + subQ->n, 0, (Q->n - subQ->n) * sizeof(*Q->G->d));
    }
    free_graph(subQ->G), subQ->G = NULL;
    return 0;
  }*/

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

  /*case QUERY_GRAPH:
    if (opaux(Q) != 0) return 1;
    Q->G = new_graph(Q->n);
    Q->G->sym = subQ->G->sym;
    for (int i = 0; i < Q->n; ++i) {
      int subI = i / r;
      Q->G->d[i] = subQ->G->d[subI] * r;
      ALLOC(Q->G->L[i], Q->G->d[i]);
      for (int subA = 0; subA < subQ->G->d[subI]; ++subA) {
        int a = subA * r, j = subQ->G->L[subI][subA] * r;
        for (int k = 0; k < r; ++k) {
          Q->G->L[i][a + k] = j + k;
        }
      }
    }
    return 0;*/

  case QUERY_NAME:
    NameOrNumber(Q->name, subQ, Q->i / r);
    sprintf(Q->name + strlen(Q->name), ".%i", Q->i % r);
    return 0;

  case QUERY_END:
    return opaux(Q);
  }

  return 1;
}
