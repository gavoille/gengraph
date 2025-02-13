#include "common.h"
#include "../util/misc.h"
#include "../util/sort.h"


int op_star(query * Q)
{
  struct link { int parent, child; }; // un parent et son enfant
  struct optim {
    int * parents; // pour chaque sommet i+subQ->n, son parent
    struct link * children; // la liste des liens ordonnée par parents
  };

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
      NALLOC(struct link, children, n);
      for (int i = 0; i < n; ++i) {
        parents[i] = randomu_r(&Q->rng, subQ->n);
        children[i] = (struct link){ parents[i], subQ->n + i };
      }
      QSORT(children, n, fcmp_int);
      INIT_OPTIM(.parents = parents, .children = children);
    }
    return 0;

  case QUERY_ADJ: {
    struct optim * optim = Q->data;
    if (Q->i < subQ->n && Q->j < subQ->n) {
      RET_a(QueryAdj(subQ, Q->i, Q->j));
    } else if (Q->i < subQ->n) {
      RET_a(!Q->directed &&
          (n <= 0 ? (Q->j - subQ->n) / -n == Q->i :
            optim->parents[Q->j - subQ->n] == Q->i));
    } else {
      RET_a(n <= 0 ? (Q->i - subQ->n) / -n == Q->j :
          optim->parents[Q->i - subQ->n] == Q->j);
    }
  }

  case QUERY_LIST: {
    struct optim * optim = Q->data;
    if (Q->i < subQ->n) {
      QueryList(subQ, Q->i);
      Q->L = subQ->L;
      Q->d = subQ->d;
      if (Q->directed) {
      } else if (n <= 0) {
        Q->d -= n;
        REALLOC(Q->L, Q->d);
        for (int j = 0; j < -n; ++j) {
          Q->L[subQ->d + j] = subQ->n + Q->i * -n + j;
        }
      } else {
        struct link * child = BSEARCH(&Q->i, optim->children, n, fcmp_int);
        if (child != NULL) {
          struct link * childBegin = child, * childEnd = child;
          while (childBegin >= optim->children && childBegin->parent == Q->i) {
            --childBegin;
          }
          ++childBegin;
          while (childEnd < optim->children + n && childEnd->parent == Q->i) {
            ++childEnd;
          }
          int nbChildren = childEnd - childBegin;
          Q->d += nbChildren;
          REALLOC(Q->L, Q->d);
          child = childBegin;
          for (int j = 0; j < nbChildren; ++j) {
            Q->L[subQ->d + j] = child->child;
            ++child;
          }
        }
      }
    } else {
      ALLOC(Q->L, 1);
      Q->d = 1;
      if (n <= 0) {
        Q->L[0] = (Q->i - subQ->n) / -n;
      } else {
        Q->L[0] = optim->parents[Q->i - subQ->n];
      }
    }
    return 0;
  }

  case QUERY_NAME:
    if (Q->i < subQ->n) {
      strcpy(Q->name, QueryName(subQ, Q->i));
    } else {
      struct optim * optim = Q->data;
      int parent = n <= 0 ? (Q->i - subQ->n) / -n : optim->parents[Q->i - subQ->n];
      sprintf(Q->name, "+%s", QueryName(subQ, parent));
    }
    return 0;

  case QUERY_END:
    if (n > 0) {
      struct optim * optim = Q->data;
      free(optim->parents);
      free(optim->children);
      return opaux(Q);
    }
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
      RET_a(n < 0);
    } else if (Q->i < subQ->n && Q->j >= subQ->n) {
      RET_a(!Q->directed);
    }
    RET_a(true);

  case QUERY_LIST: {
    int nApex = abs(n);
    if (Q->i < subQ->n) { // sommet du graphe opérande
      QueryList(subQ, Q->i);
      Q->d = subQ->d;
      Q->L = subQ->L;
      if (!Q->directed) {
        Q->d += nApex;
        REALLOC(Q->L, Q->d);
        for (int j = 0; j < nApex; ++j) {
          Q->L[subQ->d + j] = subQ->n + j;
        }
      }
    } else { // sommet rajouté
      Q->d = subQ->n;
      REALLOC(Q->L, subQ->n);
      for (int j = 0; j < subQ->n; ++j) {
        Q->L[j] = j;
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
      strcpy(Q->name, QueryName(subQ, Q->i));
    } else {
      sprintf(Q->name, "+%d", Q->i - subQ->n);
    }
    return 0;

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
    QueryList(subQ, Q->i / r);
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
    sprintf(Q->name, "%s.%i", QueryName(subQ, Q->i / r), Q->i % r);
    return 0;

  case QUERY_END:
    return opaux(Q);
  }

  return 1;
}


int op_cartesian_prod(query * Q)
{
  query * subQ1 = Q->param.Q[0],
    * subQ2 = Q->param.Q[1];

  switch (Q->code) {
  case QUERY_INIT:
    if (opaux(Q) != 0) return 1;
    RET_n(subQ1->n * subQ2->n);

  case QUERY_ADJ: {
    int i1 = Q->i % subQ1->n,
      i2 = Q->i / subQ1->n,
      j1 = Q->j % subQ1->n,
      j2 = Q->j / subQ1->n;
    if (i1 == j1) {
      if (i2 == j2) {
        RET_a(QueryAdj(subQ1, i1, j1) && QueryAdj(subQ2, i2, j2));
      }
      RET_a(QueryAdj(subQ2, i2, j2));
    } else if (i2 == j2) {
      RET_a(QueryAdjOrdered(subQ1, i1, j1));
    }
    RET_a(false);
  }

  case QUERY_LIST: {
    int i1 = Q->i % subQ1->n,
      i2 = Q->i / subQ1->n;
    QueryList(subQ1, i1);
    QueryList(subQ2, i2);
    Q->d = subQ1->d + subQ2->d;
    ALLOC(Q->L, Q->d);
    int j = 0;
    for (int k = 0; k < subQ1->d; ++k) {
      Q->L[j] = subQ1->L[k] + i2 * subQ1->n;
      ++j;
    }
    for (int k = 0; k < subQ2->d; ++k) {
      Q->L[j] = subQ2->L[k] * subQ1->n + i1;
      ++j;
    }
    free(subQ1->L);
    free(subQ2->L);
    return 0;
  }

  case QUERY_NAME: {
    int i1 = Q->i % subQ1->n,
      i2 = Q->i / subQ1->n;
    sprintf(Q->name, "%s,%s", QueryName(subQ1, i1), QueryName(subQ2, i2));
    return 0;
  }

  case QUERY_END:
    return opaux(Q);
  }

  return 1;
}


int op_tensor_prod(query * Q)
{
  query * subQ1 = Q->param.Q[0],
    * subQ2 = Q->param.Q[1];

  switch (Q->code) {
  case QUERY_INIT:
    if (opaux(Q) != 0) return 1;
    RET_n(subQ1->n * subQ2->n);

  case QUERY_ADJ: {
    int i1 = Q->i % subQ1->n,
      i2 = Q->i / subQ1->n,
      j1 = Q->j % subQ1->n,
      j2 = Q->j / subQ1->n;
    RET_a(QueryAdj(subQ2, i2, j2) && QueryAdjOrdered(subQ1, i1, j1));
  }

  case QUERY_LIST: {
    int i1 = Q->i % subQ1->n,
      i2 = Q->i / subQ1->n;
    QueryList(subQ1, i1);
    QueryList(subQ2, i2);
    Q->d = subQ1->d * subQ2->d;
    ALLOC(Q->L, Q->d);
    int k = 0;
    for (int j1 = 0; j1 < subQ1->d; ++j1) {
      for (int j2 = 0; j2 < subQ2->d; ++j2) {
        Q->L[k] = subQ2->L[j2] * subQ1->n + subQ1->L[j1];
        ++k;
      }
    }
    free(subQ1->L);
    free(subQ2->L);
    return 0;
  }

  case QUERY_NAME: {
    int i1 = Q->i % subQ1->n,
      i2 = Q->i / subQ1->n;
    sprintf(Q->name, "%s,%s", QueryName(subQ1, i1), QueryName(subQ2, i2));
    return 0;
  }

  case QUERY_END:
    return opaux(Q);
  }

  return 1;
}
