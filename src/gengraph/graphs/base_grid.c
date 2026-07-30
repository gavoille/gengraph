#include "common.h"
#include "../util/query.h"


#define DIMAX 64 // dimension maximum pour un graphe (hypercube, pancake...)


int grid(query* Q)
/*
  Modifie Q->i et Q->j.
*/
{
  int const d = Q->param.i[0];

  switch (Q->code) {
  case QUERY_INIT: {
    if (d < 0) FatalError(GGERR_INVALID_PARAMETER); // paramètre incorrect
    if (d > DIMAX) FatalError(GGERR_TOO_MANY_PARAMETERS, Q->gType, Q->gName);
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
    bool z = true; // z=vrai ssi toutes les dimensions sont <= 10
    int R[DIMAX], i = Q->i;
    for (int k = d - 1; k >= 0; --k) {
      int b = Q->param.i[d - k];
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
  if((Q->code==QUERY_ADJ)&&((Q->i|Q->j)==Q->n-1)&&((Q->i&Q->j)==0)) RET_a(1);
  // sommets opposés
  return grid(Q);
}
