#ifndef GENGRAPH_GRAPH_ADJACENCY_H
#define GENGRAPH_GRAPH_ADJACENCY_H


#include "settings.h"
#include "util_graph.h"
#include "query_xy.h"


#define EULER_MASCHERONI 0.5772156649015328606 // sert pour func1()


/* code souvent utilisé dans les fonctions d'adjacence */
#define TEST_n()     do { if(Q->n<1){ Q->n=0; return 0; } } while(false)
#define SET_n(X)     do { Q->n=(X); TEST_n(); } while(false)
#define RET_n(X)     do { Q->n=(X); if(Q->n<1) Q->n=0; return 0; } while(false)
#define RET_a(X)     do { Q->a=(X); return 0; } while(false)
#define RET_error(X) do { Q->error=(X); return 1; } while (false)

/*
#include <boost/preprocessor/control/if.hpp>
#define RET_n(X)     BOOST_PP_IF(0,                                     \
                                 do { return Q->n=0; } while(false),          \
                                 do { Q->n=(X); if(Q->n<1) Q->n=0; return 0; } while (false) \
                                 )
*/


// codes pour la fonction SortInt()
enum {
  SORT_INC,     // tri croissant selon les valeurs
  SORT_DEC,     // tri décroissant selon les valeurs
  SORT_INC_RANK,// donne le rang des valeurs de T dans l'ordre croissant
  SORT_DEC_RANK,// donne le rang des valeurs de T dans l'ordre décroissant
  SORT_FREQv,   // donne la fréquence des valeurs de T
  SORT_FREQe,   // donne la fréquence des éléments de T
  SORT_INDEXi,  // donne l'indice des éléments de T dans l'ordre croissant
  SORT_INDEXe,  // donne les éléments de T dans l'ordre croissant
};

// codes pour Dyck()
enum {
  DYCK_BINOM,
  DYCK_WALK,
  DYCK_WORD,
  DYCK_TREE,
  DYCK_KTREE,
};

// codes pour subdivision()
enum {
  SUBDIV_UNIF,
  SUBDIV_RAND,
  SUBDIV_RAND1,
};


inline int lg(unsigned long n)
/*
  Renvoie le plus petit entier k tel que n < 2^k. Autrement dit k est
  tel que 2^{k-1} <= n < 2^k. D'où:

             / 1+floor{log_2(n)} si n>0     n  │ 0 1 2 3 4 5 6 7 8 9 ...
   lg(n) := {                             ─────┼─────────────────────────
             \ 0 sinon (n=0)              lg(n)│ 0 1 2 2 3 3 3 3 4 4 ...

  Lorsque n>0, c'est aussi le nombre de bits dans l'écriture binaire
  de n, et c'est également un de plus que la position du bit de poids
  fort.

  NB: on peut calculer lg(lg(...(lg(n))...)) sans erreur, car lg(n)≥0
  est défini pour tout entier n≥0. Il s'agit aussi de la fonction
  fls(n) (ou flsl() ou flsll()) que l'on peut implémenter comme ceci:

       int k=0;
       while(n>0) n>>=1, k++;
       return k;

  On peut aussi utiliser __builtin_clzl(n) qui est une macro qui
  compte le nombre de zéros à gauche (Count Leading Zeros) pour un
  unsigned long n. Mais cela donne 63 pour n=0 (au lieu de 64).
*/
{
#if defined(__APPLE__) && defined(__MACH__) // Apple OSX and iOS (Darwin)
  return flsl(n);
#else
  return 64-__builtin_clzl(n)-(n==0);
#endif
}


inline double Norme_dxy(double dx, double dy)
/*
  Calcule la longueur du vecteur de coordonnées (dx,dy) selon la norme
  définie par SETT.norm. Renvoie NORM_FAIL si aucune norme n'a été trouvée
  (ce qui en principe ne devrait jamais arriver).

  Principe pour le calcul de NORM_POLY: On considère un polygone
  convexe régulier centré sur l'origine de cercle inscrit de rayon
  unité et orienté de sorte que son côté le plus à droit soit
  vertical. Ce côté est numéroté 0, les autres successivement en
  tournant vers la gauche 1,2,...,(SETT.normPoly)-1. Notez que
  SETT.normPoly>=3. Tout d'abord on cherche le numéro i du côté du
  polygone qui est coupé par la demi-droite D partant de l'origine et
  passant par le point (x,y). Soit a l'angle de la droite D. L'angle
  inférieur du côté i juste en dessous de D est i*p0-p0/2, où p0 est
  l'angle entre deux coins consécutifs du polygone, c'est-à-dire
  i*p0-p0/2 <= a < i*p0+p0/2. On tourne (virtuellement) la figure à
  droite de i côtés, soit d'un angle de i*p0, de sorte que côté i soit
  vertical.  Il intersecte alors la droite des abscisses en son milieu
  à l'abscisse 1 précisément. Le point d'intersection entre D et ce
  côté est à distance h=1/cos(b) où b=a-i*p0 est l'angle entre D et le
  milieu du côté i puisque h*cos(b)=1. La distance recherchée est
  simplement hypot(x,y)/h = hypot(x,y)*cos(b). Notons qu'il n'est pas
  possible d'avoir cos(b)=0 puisque D ne peut être parallèle au i-ème
  côté.

  La norme hyperbolique (NORM_HYPER) correspond à la distance
  hyperbolique par rapport à l'origine (0,0). Pour le calcul
  hyperbolique entre deux point quelconques, il faut passer par la
  donction dist_ij() qui dépend alors des points et pas seulement de
  la différence des points.
*/
{
  switch(SETT.norm){
  case NORM_L1:   return (dx+dy);       // norme L1
  case NORM_L2:   return hypot(dx,dy);  // norme L2
  case NORM_LMAX: return max(dx,dy);    // norme Lmax
  case NORM_LMIN: return min(dx,dy);    // norme Lmin
  case NORM_POLY:;                      // norme polygonale
    double const p0=M_2xPI/SETT.normPoly;    // NB: ici SETT.normPoly>=3
    double const a=atan2(dy,dx);
    return hypot(dx,dy)*cos(a-p0*floor(a/p0+0.5));
  case NORM_HYPER: return 2*atanh(hypot(dx,dy)); // norme hyperbolique
  default: return NORM_FAIL;            // norme indéterminée
  }
}

inline double dist_ij(query const* Q)
/*
  Calcule la distance entre les points (Q->pos[Q->i].x,Q->pos[Q->i].y)
  et (Q->pos[Q->j].x,Q->pos[Q->j].y) selon la norme définie par SETT.norm
  (voir Norme_dxy).  Il faut faire attention que la norme n'est pas
  toujours symétrique en i et j, comme pour NORM_POLY avec p impair.

  Pour la distance hyperbolique, on ne fait pas appel à la norme qui
  n'est définie que pour un vecteur depuis l'origine, pas pour une
  différence de points. Aussi les points doivent être situés à
  l'intérieur du disque unité centré sur l'origine, sinon soit il y
  une division par 0 (si un des points est situé sur le cercle) ou la
  valeur renvoyée peut-être négative.
*/
{
  if(SETT.norm==NORM_HYPER){
    double const
      u=Q->pos[Q->i].x*Q->pos[Q->i].x+Q->pos[Q->i].y*Q->pos[Q->i].y,
      v=Q->pos[Q->j].y*Q->pos[Q->j].x+Q->pos[Q->j].y*Q->pos[Q->j].y,
      dx=Q->pos[Q->i].x-Q->pos[Q->j].x,
      dy=Q->pos[Q->i].y-Q->pos[Q->j].y;
    return acosh(1+2*(dx*dx+dy*dy)/(1-u*u)/(1-v*v));
  }
  return Norme_dxy(fabs(Q->pos[Q->i].x-Q->pos[Q->j].x),
                   fabs(Q->pos[Q->i].y-Q->pos[Q->j].y));
}

double distgone(query const* Q, int i, int p, int k, double w);

double func1(double k, void const* n);

double Minimize(double (*f)(double, void const*), void *info, double ax, double bx, double tol);


int* Dyck(int* R, int n, int k, int code);

int NextPermutation(int* P, int n, int const *C);

int NextSet(int* S, int n, int k);

int NextArrangement(int* S, int* P, int n, int k);

int* NextPart(int* S, int n, int s, int* C);

int* NextIntPartition(int* S, int n, int* t);

int* RandomIntPartition(int* S, int n);


int SetCmp(int *T1, int *T2, int n1, int n2);

int SetSearch(int u, int const* T, int n, int sort);

int Binom(int n, int k);

int *SortInt(int* T, int* R, int n, int a, int* m, int code);

graph* Subdivision(graph* H, int n, int code);


int free_pos(query* Q);
int free_rep(query* Q);

int adjacency_rep(query* Q);
int graph_rep(query* Q);


#endif
