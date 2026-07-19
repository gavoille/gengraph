#include "common.h"


static int FindPart(int * wrap, int r, int i)
/* Trouve la part de i par dichotomie. */
{
  int s = 0, k;
  while (s + 1 < r) {
    k = (s + r) >> 1;
    if (i < wrap[k]) {
      r = k;
    } else {
      s = k;
    }
  }
  return s;
}


int rpartite(query* Q)
/*
  Utilise i<j.

  Les sommets sont numérotés consécutivement dans chacune des
  parts. Utilise un tableau wrap : wrap[k]=a_1+...+a_k
  est la k-ième somme partielle, avec wrap[0]=0. Donc les sommets de
  la part i sont numérotés de wrap[i-1] à wrap[i] (exclu).
*/
{
  int r = Q->param.i[0];

  switch (Q->code) {
  case QUERY_INIT: {
    if (r <= 0) RET_n(0);
    NALLOC(int, wrap, r + 1);
    Q->data = wrap;
    Q->n = wrap[0] = 0;
    for (int k = 1; k <= r; ++k) {
      if (Q->param.i[k] <= 0) RET_n(0);
      Q->n += Q->param.i[k];
      wrap[k] = Q->n;
    }
    return 0;
  }

  case QUERY_ADJ: {
    int * wrap = Q->data;
    /*
      Pour calculer l'adjacence, avec i<j, on calcule les numéros de
      la part de i et de j : adjacent ssi part(i)<>part(j). Pour cela,
      on fait une recherche dichotomique de la part de i (c'est-à-dire
      d'un k tq wrap[k]<=i<wrap[k+1]). La complexité est O(log(r)),
      r=#parts.
    */

    // Cherche la part de i dans [s,r[ : au départ c'est dans [0,r[
    int s = 0, k = r >> 1;
    while (s + 1 < r) {
      if (Q->i < wrap[k]) {
        if (Q->j >= wrap[k]) RET_a(1); // i et j sont dans des parts <>
        r = k; // ici i<j<wrap[k] : on cherche dans [s,k[
      } else { // ici wrap[k]<=i<j
        if (Q->j < wrap[k + 1]) RET_a(0); // i et j sont dans la part k
        s = k; // ici wrap[k]<=i<j : on cherche dans [k,r]
      }
      k = (s + r) >> 1;
    }
    RET_a(Q->j >= wrap[k + 1] ? 1 : 0); // ici i est dans la part k. On vérifie si j aussi
  }

  case QUERY_LIST: {
    int * wrap = Q->data;
    int k = FindPart(wrap, r, Q->i), // Q->i est dans la part k
      s = wrap[k + 1],
      d = 0;
    if (Q->directed) {
      ALLOC(Q->L, Q->n - s);
    } else {
      ALLOC(Q->L, Q->n - (wrap[k + 1] - wrap[k]));
      r = wrap[k];
      for (int j = 0; j < r; ++j) {
        Q->L[d] = j;
        ++d;
      }
    }
    for (int j = s; j < Q->n; ++j) {
      Q->L[d] = j;
      ++d;
    }
    Q->d = d;
    return 0;
  }

  case QUERY_NAME: {
    int * wrap = Q->data;
    int k = FindPart(wrap, r, Q->i); // Q->i est dans la part k
    sprintf(Q->name, "%d:%d", k, Q->i - wrap[k]);
    return 0;
  }
  }

  return 1;
}
