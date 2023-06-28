#include "util_graph.h"


extern inline list *new_list(void);
extern inline list *Insert(list *p, int v, int t);


/* Fonctions de comparaisons pour les tris, voir la section correspondante dans util.c */

int fcmp_point(point const *P, point const *Q)
/* Compare deux points, pour qsort(). */
{
  if(P->x < Q->x) return -1;
  if(P->x > Q->x) return 1;
  if(P->y < Q->y) return -1;
  if(P->y > Q->y) return 1;
  return 0;
}

int fcmp_profile(int *const *P, int *const *Q)
/*
  Compare deux profils, pour qsort(). Les profils de plus grande
  longueur sont classés avant les plus courts, ceux-ci étant plus
  discriminants.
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
/*
  Compare les identifiants de deux graphes. Sert pour qsort() et
  bsearch(). Ici, P et Q sont des pointeurs de (graph*).
*/
{
  int const p=(*P)->id, q=(*Q)->id;
  return p<q ? -1 : p>q ? 1 : 0;
}

int fcmp_stretch(triplet const *P, triplet const *Q)
/*
  Compare les ratios P.x/P.y et Q.x/Q.y, dans le cas de ratios
  irréductibles. Sert pour routing_test().
*/
{
  int const p=P->x*Q->y, q=P->y*Q->x;
  return p<q ? -1 : p>q ? 1 : 0;
}

int fcmp_edge(edge const *e1, edge const *e2)
/* Comparaison du poids de deux arêtes pour qsort(). */
{
  double const x = e1->w, y = e2->w;
  return x<y ? -1 : x>y ? 1 : 0;
}
