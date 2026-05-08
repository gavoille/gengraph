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

  case QUERY_NAME: {
    bool z = true; // z=vrai ssi toutes les dimensions sont <= 10
    int R[DIMAX], i = Q->i;
    for (int k = d-1; k>=0; --k) {
      int b = Q->param.i[d-k];
      R[k] = i % b;
      i /= b;
      z = z && (b <= 10);
    }
    name_vector(Q->name, R, d, z ? "" : ",", z ? "" : "()", 0, "%d");
    return 0;
  }

  case QUERY_INIT: {
    if (d < 0) FatalError(GGERR_INVALID_PARAMETER); // paramètre incorrect
    if (d > DIMAX) FatalError(GGERR_TOO_MANY_PARAMETERS, Q->gType, Q->gName);
    NALLOC(bool, wrap, d); // vrai s'il faut boucler sur la dimension
    Q->n = 1;
    for (int k = 0; k < d; ++k) {
      int p = Q->param.i[k + 1];
      wrap[k] = p < 0;
      p = abs(p);
      Q->param.i[k + 1] = p;
      Q->n *= p;
    }
    Q->data = wrap;

    

    // Si l'utilisateur a activé -xy dim >=2, on pré-remplit les positions
    if (Q->xy != NULL && Q->xy->dim >= 2) {
        int *sizes = Q->param.i + 1; // tailles de chaque dimension (positives)
        free(Q->xy->pos);
        Q->xy->pos = malloc(Q->n * sizeof(point));
        // Vecteurs de décalage pour les dimensions supplémentaires (k >= 3)
        // Choisis pour être linéairement indépendants et éviter toute superposition.
        double const shifts[][3] = {
            { 0.3,  0.1,  0.0},  // k = 3
            {-0.1,  0.3,  0.1},  // k = 4
            { 0.2, -0.2,  0.3},  // k = 5
            {-0.3, -0.1,  0.2},  // k = 6
            { 0.1, -0.3, -0.1},  // k = 7
            {-0.2,  0.2, -0.3},  // k = 8
            // … à compléter jusqu’à DIMAX si nécessaire
        };
        for (int i = 0; i < Q->n; ++i) {
            int remaining = i;
            double x = 0.0, y = 0.0, z = 0.0;
            // On parcourt les dimensions de 0 (la plus rapide) à d-1
            for (int k = 0; k < d; ++k) {
                int b = sizes[k];
                int coord = remaining % b;
                remaining /= b;
                if (k == 0)          x = coord;
                else if (k == 1)     y = coord;
                else if (k == 2)     z = coord;
                else if (k - 3 < (int)(sizeof(shifts)/sizeof(shifts[0]))) {
                    // Ajoute un décalage proportionnel à la coordonnée
                    x += coord * shifts[k-3][0];
                    y += coord * shifts[k-3][1];
                    z += coord * shifts[k-3][2];
                }
                // Si trop de dimensions, on ignore les supplémentaires
                // (elles seront projetées orthogonalement, ce qui peut entraîner
                //  des superpositions, mais on ne peut pas tout représenter en 3D)
            }
            Q->xy->pos[i].x = x;
            Q->xy->pos[i].y = y;
            Q->xy->pos[i].z = z;
        }
        Q->xy->type = XY_USER;
    }
    return 0;
  }

  case QUERY_ADJ: {
    if (Q->directed && Q->j > Q->i) RET_a(0);
    bool * wrap = Q->data;
    int z = 0, k = 0, b = 0;
    while (k < d && b < 2) {
      int p = Q->param.i[k + 1];
      int x = Q->i % p, y = Q->j % p;
      int h = abs(x - y);
      if (h == 0) ++z;
      if (h > 1 && wrap[k] && ((x == 0 && y == p - 1) || (y == 0 && x == p - 1))) h = 1;
      if (h == 1) ++b;
      Q->i /= p;
      Q->j /= p;
      ++k;
    }
    RET_a(b == 1 && z == d - 1 ? 1 : 0);
  }

  case QUERY_LIST: {
    bool * wrap = Q->data;
    int jmp = 1; // saut à faire pour aller dans l'une des dimensions
    ALLOC(Q->L, d * 2);
    Q->d = 0;
    for (int k = 0; k < d; ++k) {
      int mul = jmp * Q->param.i[k + 1]; // encadrement du segment dans la dimension
      if (Q->i % mul < jmp) { // on est sur le début du segment
        if (wrap[k]) {
          Q->L[Q->d] = Q->i + mul - jmp;
          ++Q->d;
        }
      } else {
        Q->L[Q->d] = Q->i - jmp;
        ++Q->d;
      }
      if (!Q->directed) {
        if (Q->i % mul + jmp >= mul) { // on est sur la fin du segment
          if (wrap[k]) {
            Q->L[Q->d] = Q->i - mul + jmp;
            ++Q->d;
          }
        } else {
          Q->L[Q->d] = Q->i + jmp;
          ++Q->d;
        }
      }
      jmp = mul;
    }
    REALLOC(Q->L, Q->d);
    return 0;
  }
  }

  return 1;
}


int clebsch(query* Q)
{
  if((Q->code==QUERY_ADJ)&&((Q->i|Q->j)==Q->n-1)&&((Q->i&Q->j)==0)) RET_a(1);
  // sommets opposés
  return grid(Q);
}
