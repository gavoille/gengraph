#include "common.h"


int rpartite(query* Q)
/*
  Utilise i<j.

  Les sommets sont numérotés consécutivement dans chacune des
  parts. Utilise un tableau wrap: wrap[k]=a_1+...+a_k
  est la k-ième somme partielle, avec wrap[0]=0. Donc les sommets de
  la part i sont numérotés de wrap[i-1] à wrap[i] (exclu).
*/
{
  int k,s,r=Q->param.i[0];
  switch(Q->code){

  case QUERY_INIT:{
    if(r<=0) RET_n(0);
    NALLOC(int,wrap,r+1);
    Q->n=wrap[0]=0;
    for(k=1;k<=r;k++){
      if(Q->param.i[k]<=0) RET_n(0);
      Q->n += Q->param.i[k];
      wrap[k]=Q->n;
    }
    Q->data=wrap;
    return 0;
  }

  case QUERY_ADJ:{
    int *wrap=Q->data;
    /*
      Pour calculer l'adjacence, avec i<j, on calcule les numéros de
      la part de i et de j: adjacent ssi part(i)<>part(j). Pour cela,
      on fait une recherche dichotomique de la part de i (c'est-à-dire
      d'un k tq wrap[k]<=i<wrap[k+1]). La complexité est O(log(r)),
      r=#parts.
    */

    // Cherche la part de i dans [s,r[: au départ c'est dans [0,r[
    s=0;
    k=r/2;
    while(s<r){
      if(Q->i<wrap[k]){
        if(Q->j>=wrap[k]) RET_a(true); // i et j sont dans des parts <>
        r=k; // ici i<j<wrap[k]: on cherche dans [s,k[
        k=(s+k)>>1;
      }else{ // ici wrap[k]<=i<j
        if(Q->j<wrap[k+1]) RET_a(false); // i et j sont dans la part k
        s=k; // ici wrap[k]<=i<j: on cherche dans [k,r]
        k=(k+r)>>1;
      }
    }
    RET_a((Q->j>=wrap[k+1])); // ici i est dans la part k. On vérifie si j aussi
  }

  case QUERY_GRAPH: {
    int * wrap = Q->data;
    Q->G = new_graph(Q->n);
    Q->G->sym = false;
    int u = 0;
    for (k = 1; k <= r; ++k) {
      s = wrap[k];
      for (; u < s; ++u) {
        ALLOC(Q->G->L[u], Q->n - s);
        Q->G->d[u] = 0;
        for (int v = s; v < Q->n; ++v) {
          AddArc(Q->G, u, v);
        }
      }
    }
    return 0;
  }
  }

  return 1;
}
