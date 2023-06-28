#include "util_graph.h"


extern inline list *new_list(void);
extern inline list *Insert(list *p, int v, int t);


/* Fonctions de comparaisons pour les tris (voir le section correspondante dans util.h et util.c) */

int fcmp_point(point const *P, point const *Q)
/* Compare deux points (paire de deux flottants) selon x, puis selon y en cas d'égalité. */
{ return dblcmp(P->x, Q->x, dblcmp(P->y, Q->y)); }

int fcmp_profile(int *const *P, int *const *Q)
/*
  Compare deux profils. Les profils de plus grande longueur sont classés
  avant les plus courts, ceux-ci étant plus discriminants.
*/
{
  int *A=*P, *B=*Q;

  if(*A>*B) return -1; // si longueur(A)>longueur(B), alors A<B
  if(*A<*B) return 1; // si longueur(A)<longueur(B), alors A>B
  // ici, profils de même longueur n=A[0]

  int n=*A; // surtout ne pas utiliser A[1]

  for(int u=2;u<n;u++){
    if(A[u]<B[u]) return -1;
    if(A[u]>B[u]) return 1;
  }

  return 0;
}

int fcmp_graphid(graph *const *P, graph *const *Q)
/* Compare les identifiants de deux graphes. */
{ return intcmp((*P)->id, (*Q)->id); }

int fcmp_stretch(triplet const *P, triplet const *Q)
/*
  Compare les ratios P.x/P.y et Q.x/Q.y, dans le cas de ratios
  irréductibles. Sert pour routing_test().
*/
{ return intcmp(P->x * Q->y, P->y * Q->x); }

int fcmp_edge(edge const *e1, edge const *e2)
/* Compare les poids de deux arêtes. */
{ return dblcmp(e1->w, e2->w); }
