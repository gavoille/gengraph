#include "common.h"
#include "../util/misc.h"
#include "../util/sort.h"
#include "../util/query.h"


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
    if (Q->i < subQ->n && Q->j < subQ->n) {
      RET_a(QueryAdj(subQ, Q->i, Q->j));
    } else if (Q->i >= subQ->n) {
      RET_a(false);
    } else {
      struct optim * optim = Q->data;
      RET_a(n <= 0 ? (Q->j - subQ->n) / -n == Q->i :
          optim->parents[Q->j - subQ->n] == Q->i);
    }
  }

  case QUERY_LIST: {
    struct optim * optim = Q->data;
    if (Q->i < subQ->n) {
      QueryList(subQ, Q->i);
      Q->L = subQ->L;
      Q->d = subQ->d;
      if (n <= 0) {
        Q->d -= n;
        REALLOC(Q->L, Q->d);
        for (int j = 0; j < -n; ++j) {
          Q->L[subQ->n + j] = subQ->n + Q->i * subQ->n + j;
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
    } else if (Q->directed) {
      Q->L = NULL;
      Q->d = 0;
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
      return NameOrNumber(Q->name, subQ, Q->i);
    } else {
      int * parents = Q->data,
        parent = n <= 0 ? (Q->i - subQ->n) / -n : parents[Q->i - subQ->n];
      NameOrNumber(subQ->name, subQ, parent);
      sprintf(Q->name, "+%s", subQ->name);
      return 0;
    }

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
      RET_a(n > 0 && Q->i < Q->j);
    } else if (Q->i < subQ->n && Q->j >= subQ->n) {
      RET_a(true);
    }
    RET_a(false);

  case QUERY_LIST: {
    int nApex = abs(n);
    if (Q->i < subQ->n) { // sommet du graphe opérande
      QueryList(subQ, Q->i);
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
    NameOrNumber(Q->name, subQ, Q->i / r);
    sprintf(Q->name + strlen(Q->name), ".%i", Q->i % r);
    return 0;

  case QUERY_END:
    return opaux(Q);
  }

  return 1;
}
