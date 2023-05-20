#ifndef GENGRAPH_UTIL_H
#define GENGRAPH_UTIL_H


#include "graph.h"


/*
  Renvoie l'entier ceil(x/y) lorsque x,y sont entiers et y<>0.
  Marche même pour les entiers négatifs.
*/
inline int iceil(int x, int y) { return x/y + (((x<0)^(y>0))&&(x%y)); }


/*
  Permute aléatoirement les n premiers éléments de T, et ceci
  indépendamment du type des éléments de T. Les paramètres sont
  évalués une seule fois comme une fonction inline.
*/
#define Permute(T,n)                            \
  do{                                           \
    int _i,_j,_n=(n);                           \
    for(_i=0;_i<_n;_i++){                       \
      _j=_i+randomu(_n-_i);                     \
      SWAP(T[_i],T[_j]);                        \
    }                                           \
  }while(0)


int gsub(string s, cstring t, cstring r);


long randomu(long const k);


inline list *new_list(void)
/*
  Crée une nouvelle liste (qui est renvoyée) comprenant une seule
  cellule (sentinelle) avec le champ ->next=NULL. Le champ ->item
  est indéterminé.
*/
{
  NALLOC(list,L,1);
  L->next=NULL;
  return L;
}

inline list *Insert(list *p, int v, int t)
/*
  Écrit (v,t) dans l'élément (->item) de la liste chaînée pointée par
  p qui ne doit pas être NULL, puis crée une nouvelle cellule qui est
  chaînée à la suite de p. On renvoit la nouvelle cellule créée. C'est
  donc un ajoût en fin de liste.
*/
{
  *p = (list){ .item=v, .type=t, .next=new_list() /* nouvelle cellule vide */ };
  return p->next;
}


inline double angle(double const x, double const y)
/*
  Renvoie l'angle de [0,2𝜋[ en radian du point de coordonnées
  cartésiennes (x,y) par rapport à l'axe des abscisses (1,0). NB:
  atan(y/x) donne un angle [-𝜋/2,+𝜋/2] ce qui n'est pas ce que l'on
  veut. On renvoie 0 si (x,y)=(0,0).
*/
{
  if(x==0){
    if(y>0) return M_PI_2;
    if(y<0) return M_PI_2+M_PI;
    return 0;
  }

  // atan(y/x) renvoie un angle entre -𝜋/2 et +𝜋/2
  // l'angle est correct si x>0 et y>0
  // si x,y de signe contraire alors atan(y/x)=-atan(y/x)

  double const a=atan(y/x);

  if(x>0){
    if(y>0) return a;
    return a+M_2PI;
  }

  return a+M_PI;
}

inline double det(double a1, double a2, double b1, double b2)
/*
  Renvoie le déterminant de deux vecteurs colonnes A=(a1,a2) et
  B=(b1,b2). Il vaut 0 si les vecteurs A et B sont colinéaires. Le
  signe de det(A,B) est celui de sin(A,B), le sinus de l'angle entre
  (OA) et (OB), O=(0,0) étant l'origine. Dit autrement, si det(A,B)>0
  alors le point B est au-dessus de la droite (OA), si det(A,B)<0 il
  est en dessous, et si det(A,B)=0, alors il est sur la droite (OA).
*/
{
  return (a1*b2)-(a2*b1);
}


/*
  Rappels de géométrie 2D:
  (voir aussi distgone() et rlt())

  1. Equation cartésienne d'une droite

     D = { (x,y) : a*x + b*y = c }
         avec (a,b) != (0,0)
         mais a=0 ou b=0 possible

  2. Equation cartésienne d'une droite D passant par deux points
     A=(xa,ya) et B=(xb,yb)

     D: (yb-ya)*x - (xb-xa)*y = xa*yb - ya*xb = det(A,B)

  3. Intersection de deux droites cartésiennes
     D1: a1*x - b1*y = c1
     D2: a2*x - b2*y = c2

     Soient les vecteurs colonnes: A=(a1,a2), B=(b1,b2), C=(c1,c2)
     Si det(A,B)=det(A,C)=0, alors les droites sont confondues
     Si det(A,B)=0 et det(A,C)<>0, alors il n'y a pas d'intersection
     Si det(A,B)<>0, alors il y a une seule intersection (x0,y0):
     x0 = -det(B,C)/det(A,B) et y0 = -det(A,C)/det(A,B)

     Ex1: 2x - (-4)y = 20   det(A,B)=-16+28  =  12
          7x - (-8)y = 52   det(B,C)=-208+160= -48
                            det(A,C)=104-140 = -36
          x0=-det(B,C)/det(A,B)=48/12=4
          y0=-det(A,C)/det(A,B)=36/12=3

     Ex2: 7x - (-5)y = 11   det(A,B)=-21+5 = -16
          1x - (-3)y =  5   det(B,C)=-25+33=   8
                            det(A,C)=35-11 =  24
          x0=-det(B,C)/det(A,B)=-8/-16=1/2
          y0=-det(A,C)/det(A,B)=-24/-16=3/2

  4. det(X,-Y) = -det(X,Y)
     det(Y,X) = -det(X,Y)
*/


int UF_Find(int x, int* parent);

inline void UF_Union(int x, int y, int* parent, int* height)
/*
  Routine UNION pour UNION-FIND, avec l'heuristique du "rang".
*/
{
  if(height[x]>height[y]) parent[y]=x;
  else{
    parent[x]=y;
    if(height[x]==height[y]) height[y]++;
  }
}


inline int lg(unsigned long n)
{
#if defined(__APPLE__) && defined(__MACH__) // Apple OSX and iOS (Darwin)
  return flsl(n);
#else
  return 64-__builtin_clzl(n)-(n==0);
#endif
}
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


int pgcd(int a, int b);


typedef int(* fcmp_t)(void const* P, void const* Q);

int fcmp_int(int const *P, int const *Q);
int fcmp_int_inv(int const *P, int const *Q);
int fcmp_double(double const *P, double const *Q);
int fcmp_point(point const *P, point const *Q);
int fcmp_profile(int *const *P, int *const *Q);
int fcmp_graphid(graph *const *P, graph *const *Q);
int fcmp_stretch(triplet const *P, triplet const *Q);
int fcmp_tabint(int const *P, int const *Q);
int fcmp_tabinteq(int const *P, int const *Q);
int fcmp_edge(edge const *e1, edge const *e2);
int fcmp_angle(double const *P, double const *Q);

void qsort2(void* T1, int w1, void* T2, int w2, int n, fcmp_t fcmp);

// Appel de qsort, qsort2 et bsearch avec la bonne taille d'élément
#define QSORT(T, n, f) qsort(T,n,sizeof(*(T)),(fcmp_t)f)
#define QSORT2(T1, T2, n, f) qsort2(T1,sizeof(*(T1)),T2,sizeof(*(T2)),n,(fcmp_t)f)
#define BSEARCH(v, T, n, f) bsearch(v,T,n,sizeof(*(v)),(fcmp_t)f)


int graphical(int const* S, int k);


int* power_law_seq(int n, double t, int *T);


#endif
