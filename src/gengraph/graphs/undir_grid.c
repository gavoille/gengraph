#include "common.h"
#include "../comput/query.h"


#define DIMAX 64 // dimension maximum pour un graphe (hypercube, pancake...)


int grid(query* Q)
/*
  Modifie Q->i et Q->j.
*/
{
  switch (Q->code) {
  case QUERY_INIT: {
    int const d = Q->param.i[0];
    Q->n = 1;
    for (int k = 0; k < d; ++k) {
      Q->n *= abs(Q->param.i[k + 1]);
    }

    NEW_REP(Q, -d, rep);
    for (int i = 0; i < Q->n; ++i) {
      int jmp = 1, // saut à faire pour aller dans l'une des dimensions
        a = 0;
      for (int k = 0; k < d; ++k) {
        int p = Q->param.i[k + 1];
        bool wrap = p < 0;
        p = abs(p);
        int mul = jmp * p; // encadrement du segment dans la dimension
        if (i % mul < jmp) { // on est sur le début du segment
          if (wrap) {
            rep[i][a] = i + mul - jmp;
            ++a;
          }
        } else {
          rep[i][a] = i - jmp;
          ++a;
        }
        jmp = mul;
      }
      if (a < d) {
        rep[i][a] = -1;
      }
    }
    return 0;
  }

  case QUERY_NAME: {
    int const d = Q->param.i[0];
    bool z = true; // z=vrai ssi toutes les dimensions sont <= 10
    int R[DIMAX], i = Q->i;
    for (int k = d - 1; k >= 0; --k) {
      int b = abs(Q->param.i[d - k]);
      R[k] = i % b;
      i /= b;
      z = z && (b <= 10);
    }
    name_vector(Q->name, R, d, z ? "" : ",", z ? "" : "()", 0, "%d");
    return 0;
  }
  }

  return graphaux_rep(Q, Q->data);
}


int clebsch(query* Q)
{
  struct optim {
    struct rep_optim * rep;
    int qeNextV;
  };

  switch (Q->code) {
  case QUERY_INIT:
    grid(Q);
    INIT_OPTIM(.rep = Q->data, .qeNextV = -1);
    return 0;

  case QUERY_REINIT: {
    struct optim * optim = Q->data;
    optim->qeNextV = -1;
    return graphaux_rep(Q, optim->rep);
  }

  case QUERY_ADJ:
    if ((Q->i | Q->j) == Q->n - 1 && (Q->i & Q->j) == 0) {
      RET_a(1); // sommets opposés
    }
    return graphaux_rep(Q, ((struct optim *)Q->data)->rep);

  case QUERY_EDGE: {
    struct optim * optim = Q->data;
    if (optim->qeNextV < 0) {
      graphaux_rep(Q, optim->rep);
      if (Q->i >= 0) {
        return 0;
      } else {
        optim->qeNextV = 0;
      }
    }
    if (optim->qeNextV < Q->n && Q->n > 2) { // ajout d'arête entre sommets opposés
      do {
        Q->i = optim->qeNextV;
        Q->j = ~optim->qeNextV & (Q->n - 1);
        ++optim->qeNextV;
      } while (Q->j <= Q->i && optim->qeNextV < Q->n);
      if (Q->j <= Q->i) {
        Q->i = Q->j = -1;
      }
    }
    return 0;
  }

  case QUERY_NAME:
    return grid(Q);

  case QUERY_END:
    free(((struct optim *)Q->data)->rep);
    return 0;
  }

  return 1;
}
