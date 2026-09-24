#ifndef GENGRAPH_COMPUT_MATH_H
#define GENGRAPH_COMPUT_MATH_H


#include "../graph.h"


#define GG_E 2.7182818284590452354 // M_E, M_PI, M_PI_2 ne sont pas standards
#define GG_PI 3.14159265358979323846
#define GG_PI_2 1.57079632679489661923 // pi/2

// constante 2𝜋, souvent utilisée (à ne pas confondre avec M_2_PI qui vaut 2/𝜋)
#define GG_2xPI 6.28318530717958647692528676655900576839

#define EULER_MASCHERONI 0.5772156649015328606 // sert pour func1()


/*
  Renvoie l'entier ceil(x/y) lorsque x,y sont entiers et y<>0.
  Marche même pour les entiers négatifs.
*/
inline int iceil(int x, int y) { return x/y + (((x<0)!=(y>0))&&(x%y!=0)); }

int IntPower(int base, int exp);


inline double StdDev(double s1, double s2, int n)
/*
  Donne l'écart type calculé à partir de la somme s1 et de la somme
  s2 du carré de n valeurs. Si n<=0, alors on retourne NaN. On
  utilise la formule écart_type(X) := √(Σ(X^2)-Σ(X)^2).
*/
{ return n>0? sqrt(s2/n - s1/n*s1/n) : nan(""); }


inline double angle(double x, double y)
/*
  Renvoie l'angle de [0,2𝜋[ en radians du point de coordonnées
  cartésiennes (x,y) par rapport à l'axe des abscisses (1,0).
  atan2(y, x) donne un angle dans ]-𝜋,+𝜋]
*/
{ return fmod(atan2(y, x) + GG_2xPI, GG_2xPI); }

inline double det(double a1, double a2, double b1, double b2)
/*
  Renvoie le déterminant de deux vecteurs colonnes A=(a1,a2) et
  B=(b1,b2). Il vaut 0 si les vecteurs A et B sont colinéaires. Le
  signe de det(A,B) est celui de sin(A,B), le sinus de l'angle entre
  (OA) et (OB), O=(0,0) étant l'origine. Dit autrement, si det(A,B)>0
  alors le point B est au-dessus de la droite (OA), si det(A,B)<0 il
  est en dessous, et si det(A,B)=0, alors il est sur la droite (OA).
*/
{ return a1 * b2 - a2 * b1; }

/*
  Rappels de géométrie 2D :
  (voir aussi distgone() et rlt())

  1. Équation cartésienne d'une droite

     D = { (x,y) : a*x + b*y = c }
         avec (a,b) != (0,0)
         mais a=0 ou b=0 possible

  2. Équation cartésienne d'une droite D passant par deux points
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

bool LinesParallel(point p1, point q1, point p2, point q2);
bool SegmentsInters(point p1, point q1, point p2, point q2);


int gcd(int a, int b);

int* power_law_seq(int n, double t, int *T);

int Binom(int n, int k);

double func1(double k, void const* n);
double Minimize(double (*f)(double, void const*), void *info, double ax, double bx, double tol);


#endif
