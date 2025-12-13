#include "math.h"
#include "../xy.h"


extern inline int iceil(int x, int y);

int IntPower(int nb, int exp)
/* Calcule une puissance entière, par dichotomie. */
{
  if (exp == 0) {
    return 1;
  } else if (exp % 2 == 1) {
    return nb * IntPower(nb, exp / 2) * IntPower(nb, exp / 2);
  }
  return IntPower(nb, exp / 2) * IntPower(nb, exp / 2);
}


extern inline double StdDev(double s1, double s2, int n);


extern inline double angle(double x, double y);

extern inline double det(double a1, double a2, double b1, double b2);

bool LinesParallel(point p1, point q1, point p2, point q2)
/*
  Indique si les droites (p1,q1) et (p2,q2) sont parallèles. Il est très
  très improbable que cela arrive étant donné les erreurs d'arrondi.
*/
{
  return det(q1.x - p1.x, q1.y - p1.y, p2.x - p1.x, p2.y - p1.y) == 0. &&
    det(p2.x - p1.x, p2.y - p1.y, q2.x - p1.x, q2.y - p1.y) == 0.;
}

bool SegmentsInters(point p1, point q1, point p2, point q2)
/*
  Renvoie vrai ssi le segment ]p1q1[ intersecte le segment
  ]p2q2[. Pour s'intersecter il faut que: (1) les points p2,q2 soient
  de part et d'autre de la droite portée par (p1q1); et (2) les points
  p1,q1 soient de part et d'autre de la droite portée par
  [p2q2]. Sinon, les points sont colinéaires et il faut tester si
  l'un des points appartient au segment de l'autre.

  Pour déterminer si point X est au-dessus, en dessous ou sur la
  droite portée par (AB) il suffit de calculer le signe de
  det(X-A,B-A).
*/
{
  double const dp2=det(q1.x-p1.x,q1.y-p1.y,p2.x-p1.x,p2.y-p1.y); // p2 au-dessus de (p1q1) ?
  double const dq2=det(q1.x-p1.x,q1.y-p1.y,q2.x-p1.x,q2.y-p1.y); // q2 au-dessus de (p1q1) ?
  double const dp1=det(q2.x-p2.x,q2.y-p2.y,p1.x-p2.x,p1.y-p2.y); // p1 au-dessus de (p2q2) ?
  double const dq1=det(q2.x-p2.x,q2.y-p2.y,q1.x-p2.x,q1.y-p2.y); // q1 au-dessus de (p2q2) ?

  if((dp2*dq2<0)&&(dp1*dq1<0)) return true; // cas général

  // est-ce que C est dans ]AB[ ?
  #define IS_IN(C,A,B)                            \
    ( (min(A.x,B.x)<C.x)&&(C.x<max(A.x,B.x))&&    \
      (min(A.y,B.y)<C.y)&&(C.y<max(A.y,B.y)) )

  if((dp2==0)&&(IS_IN(p2,p1,q1))) return true; // p2 dans ]p1q1[
  if((dq2==0)&&(IS_IN(q2,p1,q1))) return true; // q2 dans ]p1q1[
  if((dp1==0)&&(IS_IN(p1,p2,q2))) return true; // p1 dans ]p2q2[
  if((dq1==0)&&(IS_IN(q1,p2,q2))) return true; // q1 dans ]p2q2[

  #undef IS_IN

  return false;
}


int pgcd(int a, int b)
/*
  Renvoie le plus grand commun diviseur de a et b. NB: a et b premier
  entre eux ssi |pgcd(a,b)|=1.
*/
{
  while(a!=0){ int c=a; a=b%a; b=c; }
  return b;
}


int* power_law_seq(int n, double t, int *T)
/*
  Écrit dans le tableau T une distribution de degré pour un graphe à
  n>0 sommets selon une loi en puissance d'exposant t>0. On renvoie
  NULL si les paramètres n et t ne sont pas corrects. La distribution
  renvoyée dans T est codée par une suite (2k,n_1,d_1,...,n_k,d_k)
  contenant k paires (n_i,d_i) signifiant n_i sommets de degré d_i. La
  taille de T est donc T[0]+1 = 2k+1. Si T=NULL, alors T est alloué et
  renvoyé, sinon il doit être assez grand pour recevoir la
  distribution. La taille de T, sans jamais dépasser 2n+1, vaut en
  théorie |T| = O(n^{1/t}). En pratique on a:

    t    n     |T|        t    n     |T|        t    n     |T|
   ----------------      ----------------      ----------------
    2.0  10^3  50         2.5  10^3  28         3.0  10^3  18
    2.0  10^4  156        2.5  10^4  70         3.0  10^4  40
    2.0  10^5  494        2.5  10^5  176        3.0  10^5  86
    2.0  10^6  1560       2.5  10^6  446        3.0  10^6  188
    2.0  10^7  4932       2.5  10^7  1122       3.0  10^7  404
   ----------------      ----------------      ----------------

  La distribution est la suivante:
  - d_1=1, n_1 = ⌊exp(a)⌋ + n-s(a)
  - d_i=i, n_i = ⌊exp(a)/i^t⌋ pour i dans [2,p(a)]
  - a est un réel minimisant |n-s(a)| avec
    s(a) := ∑_{i=1}^{p(a)} ⌊exp(a)/i^t⌋
    p(a) := ⌊exp(a/t)⌋

  Attention ! Dans l'article original de [Lu01], il y a une erreur
  dans le signe du terme correctif r=n-s(a) pour les sommets de degré
  1. Il faut faire +r et non -r comme c'est écrit.

  Le nombre de paires (n_i,d_i) dans T est exactement p(a). Si n>0,
  alors T contient au moins 1 paire (et au plus n), car les d_i sont
  différents. On a s(0)=1 car p(0)=1. Aussi si a>=ln(n)+1, alors s(a)
  ≥ floor{exp(a)} ≥ n.

  En choisissant a0=0 et a1=ln(n)+1, on a alors s(a0) <= n <=
  s(a1). La fonction s(a) étant croissante, pour minimiser n-s(a) on
  réalise une recherche binaire pour a dans [a0,a1]. Le nombre
  d'itérations est au plus 64 (car sizeof(double)*8=64).
*/
{
  if((t<=0)||(n<=0)) return NULL;

  /* calcule la valeur de 'a' optimale */

  double a0=0,a1=log(n)+1.0; // intervalle pour a
  double a,b,e; // a=milieu de [a0,a1], b=meilleur a
  int p,i,j,s,cont=1; // cont=1 ssi on continue le calcul
  int r=0; // r=valeur minimum (=0 au départ)

  do{
    a=(a0<a1)? (a0+a1)/2 : a0; // si a0>=a1, on calcule s puis on s'arrête
    if((a==a0)||(a==a1)) cont=0; // intervalle trop faible, on calcule s puis on s'arrête
    e=exp(a); p=(int)exp(a/t); // p=nombre de paires, NB: p>=1
    for(s=0,i=1;i<=p;++i) s += (int)(e/pow(i,t)); // calcule s=s(a)
    if(s==n) cont=0; // valeur optimale, on va avoir b=a
    if((r==0)||(abs(n-s)<abs(r))) b=a,r=n-s; // NB: si s=n, alors b=a
    if(s<n) a0=a; // on est avant n
    if(s>n) a1=a; // on est après n
  }while(cont);

  // ici on a calculé b, le meilleur a

  e=exp(b);
  p=(int)exp(b/t); // nombre de paires
  if(T==NULL) ALLOC(T,2*p+1);
  T[0]=2*p; // taille du tableau

  // écrit la distribution dans T
  for(j=i=1;i<=p;++i){
    T[j++]=(int)(e/pow(i,t)); // NB: si i=1, T[1]=floor(exp(b))
    T[j++]=i;
  }
  DEBUG(PRINT(j););

  T[1]+=r; // correction pour les sommets de degré 1

  return T;
}


int Binom(int n, int k)
/*
  Calcule l'entier B={n choose k}.  L'algorithme utilisé ici est en
  O(k). Il n'utilise que des multiplications et divisions entières sur
  des entiers en O(B), sans aucun tableau.

  L'algorithme classique issu du Triangle de Pascal, qui lui est en
  O(n*k), utilise un espace en O(k) (tableaux d'entiers en O(B)). Par
  contre il n'utilise que des additions sur des entiers en O(B).

  Principe: B = n x (n-1) x ... x (n-k+1) / k x (k-1) x ... x 1

  On réecrit B en (((((n/1) x (n-1)) / 2) x (n-2)) / 3) ...
  c'est-à-dire en multipliant le plus grand numérateur et en divisant
  par le plus petit numérateur. Chaque terme est ainsi un certain
  binomial, et donc toujours un entier.

  Catalan(n) = Binom(2n,n)/(n+1). On peut aussi calculer ce nombre
  avec Catalan(0)=1 et Catalan(n) = (2*(2n-1)*Catalan(n-1)/(n+1).
*/
{
  int B,s,i;
  for(B=s=n,i=2;i<=k;++i) B=(B*(--s))/i;
  return B;
}


double func1(double k, void const* n)
/*
  Fonction définie par:

                   f(k,n) := 2*n/k + (k-1)*(H(k)+1)

  avec H(k) := 1+1/2+1/3+...1/k ~ ln(k)+0.577... + 0.5/k + o(1/k),
  c'est-à-dire le k-ième nombre harmonique. Le minimum de cette
  fonction est 2*sqrt(n*ln(n*ln(n))) et est atteint pour un k ~
  0.5*sqrt(2n/ln(n/ln(n)) ce qui est toujours dans l'intervalle [1,n].
*/
{
  return 2.*(*((int const*)n))/k + (k-1.) * (log(k) + EULER_MASCHERONI + .5/k + 1.);
}


double Minimize(double (*f)(double, void const*), void *info, double ax, double bx, double tol)
/*
  Calcule et renvoie l'abscisse x0 de l'intervalle [ax,bx] du minimum
  de la fonction f(x,info). La valeur de tolérance "tol" indique la
  précision souhaitée, tol=0 signifiant la précision maximale. Pour la
  cherche d'un maximum, il suffit de prendre -f(x,info).

  L'algorithme est un mélange de la recherche selon le nombre d'or
  (afin de minimisé le nombre d'appels à f(x,info) et de
  l'interpolation quadratique (pour mieux approché la
  solution).

  Pour la recherche selon le nombre d'or, l'idée est qu'on choisit
  deux points v<w de [a,b] (au départ a=ax et b=bx), et de réduire la
  recherche à [a,w] ou à [v,b], intervalles se chevauchant. Si
  f(v)<f(w), alors le minimum ne peut être que dans [a..v..w] à cause
  du point v. On recommence donc avec [a,w] sinon avec [v,b]. Un choix
  judicieux de v et w (basé sur le nombre d'or) permet de ne calculer
  f() sur qu'un seul nouveau point.

  Pour l'interpolation quadratique, l'idée est qu'avec un point x de
  [a,b] calcule la parabole passant par f(a),f(b) et f(x), et on prend
  comme nouveau milieu le point le plus bas de la parabole dans [a,b].
  L'algorithme mélange les deux techniques.

  Voir le "free software optimize.c" du R's project dans:
  https://svn.r-project.org/R/trunk/src/library/stats/src/

  Notes sur math.h:
  - nextafter(x,y)=plus petit double après x en direction de y
  - fma(x,y,z)=x*y+z
  - fdim(x,y)=x-y si x>y, et 0 sinon
*/
{
#define K_MINIMUM        0.3819660112501051518 // = (3-sqrt(5))/2

  double a,b,d,e,p,q,r,u,v,w,x;
  double fu,fv,fw,fx,xm,tol1,tol2,tol3;

  static double eps=-1; // on ne calcule eps qu'une seule fois
  if(eps<0) eps=sqrt(nextafter(0,1)); // racine carrée du plus petit double > 0
  if(tol<=0) tol=1E-10; // en dessous, cela ne marche pas toujours !?!

  a=ax,b=bx;
  w=v=x=fma(K_MINIMUM,b-a,a); // K*(b-a)+a
  fw=fv=fx=f(x,info);

  tol1=nextafter(1,2); // le plus petit double > 1
  tol3=tol/3;
  d=e=0;

  for(;;){
    xm=(a+b)/2; // xm=milieu de [a,b]
    tol1=eps*fabs(x)+tol3;
    tol2=2*tol1;

    // critère d'arrêt
    if(fabs(x-xm)<=tol2-(b-a)/2) break;

    p=q=r=0;
    if(fabs(e)>tol1){ // fit parabola
      r=(x-w)*(fx-fv);
      q=(x-v)*(fx-fw);
      p=(x-v)*q-(x-w)*r;
      q=(q-r)*2;
      if(q>0) p=-p; else q=-q;
      r=e;
      e=d;
    }

    if((fabs(p)>=fabs(q*r/2))||(p<=q*(a-x))||(p>=q*(b-x))){
      // étape: recherche nombre d'or
      e=(x<xm)? b-x : a-x;
      d=K_MINIMUM*e;
    }
    else{ // étape: interpolation quadratique
      d=p/q;
      u=x+d;
      // u ne doit pas trop près de a ou b
      if((u-a<tol2)||(b-u<tol2)){ d=tol1; if(x>=xm) d=-d; }
    }

    // on va évaluer f en u, qui ne doit pas être trop près de x
    if(fabs(d)<tol1) u=(d>0)? x+tol1 : x-tol1;
    else u=x+d;

    fu=f(u,info); // calcul de f(u)

    // met à jour a,b,v,w,x puis recommence
    if(fu<=fx){
      if(u<x) b=x; else a=x;
      v=w; fv=fw;
      w=x; fw=fx;
      x=u; fx=fu;
    }else{
      if(u<x) a=u; else b=u;
      if((fu<=fw)||(w==x)){
        v=w; fv=fw;
        w=u; fw=fu;
      }else
        if((fu<=fv)||(v==x)||(v==w)){ v=u; fv=fu; }
    }

  }

  return x;
#undef K_MINIMUM
}
