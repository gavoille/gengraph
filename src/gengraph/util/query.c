#include "query.h"
#include "math.h"
#include "misc.h"
#include "../xy.h"


void QueryRandomChangePos(query * Q, int i, int j, long * lastEdge, int nPerEdge)
/*
  Positionne le générateur de la requête Q pour les valeurs de l'arête
  (i, j), sachant que la précédente arête générée est *lastEdge et que
  nPerEdge valeurs sont générées pour une arête. *lastEdge doit valoir
  -1 si aucune arête n'a encore été générée et il est mis à jour par la
  fonction.

  Pour calculer le numéro de l'arête (curEdge) dans le cas non orienté,
  on calcule la taille du triangle de la matrice d'adjacence et on en
  retire la partie à ne pas compter.
*/
{
  int const n = Q->n;
  if (!Q->directed && i > j) swap(&i, &j);
  long const curEdge = Q->directed ? i * n + j :
      n * (n + 1) / 2 - (n - i) * (n - i + 1) / 2 - i + j;
  RandomChangePos(&Q->rng, Q->seed, (*lastEdge + 1) * nPerEdge, curEdge * nPerEdge);
  *lastEdge = curEdge;
}


double Norme_dxy(query_xy const* xy, double dx, double dy, double dz)
/*
  Calcule la distance définie par xy->norm entre (0,0) et le point
  (dx,dy). Attention! fabs() n'est pas appliquée à dx et dy. Donc,
  dans le cas d'une norme (et pas d'une distance générale), il faut
  plutôt appeler Norme_dxy(xy,fabs(dx),fabs(dy)) pour obtenir la
  norme. Renvoie NORM_FAIL si aucune norme n'a été trouvée (ce qui en
  principe ne devrait jamais arriver).

  Principe pour le calcul de NORM_POLY: On considère un polygone
  convexe régulier centré sur l'origine de cercle inscrit de rayon
  unité et orienté de sorte que son côté le plus à droit soit
  vertical. Ce côté est numéroté 0, les autres successivement en
  tournant vers la gauche 1,2,...,(xy->normPoly)-1. Notez que
  xy->normPoly>=3. Tout d'abord on cherche le numéro i du côté du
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
  hyperbolique entre deux point quelconques, il faut passer par les
  fonctions dist_ij() ou dist_pq() qui dépendent alors des points et
  pas seulement de la norme du vecteur différence.
*/



/*
  Calcule la distance définie par xy->norm entre l’origine et le point
  (dx, dy, dz). Les paramètres dx, dy, dz sont supposés être les valeurs
  absolues des différences de coordonnées (sauf pour NORM_HYPER et
  NORM_POLY qui restent en 2D). Si xy->dim < 3, dz est ignoré.
*/


{
  switch (xy->norm) {
  case NORM_L1:
    return dx + dy + (xy->dim >= 3 ? dz : 0.0);

  case NORM_L2: {
    double d2 = dx*dx + dy*dy;
    if (xy->dim >= 3) d2 += dz*dz;
    return sqrt(d2);
  }

  case NORM_LP: {
    double sum = pow(dx, xy->normLp) + pow(dy, xy->normLp);
    if (xy->dim >= 3) sum += pow(dz, xy->normLp);
    return pow(sum, 1.0 / xy->normLp);
  }

  case NORM_LMAX:
    if (xy->dim >= 3)
      return max(max(dx, dy), dz);
    else
      return max(dx, dy);

  case NORM_LMIN:
    if (xy->dim >= 3)
      return min(min(dx, dy), dz);
    else
      return min(dx, dy);

  case NORM_POLY:
    // Norme polygonale 2D uniquement
    {
      double const p0 = M_2xPI / xy->normPoly;
      double const a  = atan2(dy, dx);
      return hypot(dx, dy) * cos(a - p0 * floor(a / p0 + 0.5));
    }

  case NORM_HYPER:
    // Distance hyperbolique depuis l’origine (2D)
    return 2.0 * atanh(hypot(dx, dy));

  default:
    return NORM_FAIL; // norme indéterminée
  }
}

double dist_pq(query_xy const* xy, point p, point q)
/*
  Calcule la distance entre les points p et q selon la norme définie
  par xy->norm.

  Il faut faire attention que la distance définie par xy->norm n'est
  pas toujours symétrique en i et j, comme pour NORM_POLY de paramètre
  (xy->normPoly) impair.

  Pour la distance hyperbolique, on ne fait pas appel à Norme_dxy()
  qui n'est définie que pour un vecteur depuis l'origine, pas pour
  deux points quelconques. Aussi les points doivent être situés à
  l'intérieur du disque unité centré sur l'origine, sinon il peut y
  avoir une division par 0 (si un des points est situé sur le cercle)
  ou la valeur renvoyée peut être négative. La formule de la distance
  est tirée de: https://en.wikipedia.org/wiki/Poincar%C3%A9_disk_model
*/
{
  double const dx = p.x - q.x;
  double const dy = p.y - q.y;
  double const dz = p.z - q.z;            // -- ajouté pour la 3D

  if (xy->norm == NORM_HYPER) {
    // La distance hyperbolique utilise une formule 2D spécifique
    double const u = p.x*p.x + p.y*p.y;
    double const v = q.x*q.x + q.y*q.y;
    double const r = dx*dx + dy*dy;
    if (r < 1.0) return acosh(1.0 + 2.0 * r / ((1.0 - u) * (1.0 - v)));
    return INFINITY;
  }

  // Pour toutes les autres normes, on passe les valeurs absolues
  return Norme_dxy(xy, fabs(dx), fabs(dy), fabs(dz));
}


double distgone(query const* Q, int i, int p, int k, double w)
/*
  Calcule la distance P_i(u,v) entre les points u = (pos[Q->i].x,
  pos[Q->i].y) et v = (pos[Q->j].x, pos[Q->j].y). Elle n'est pas
  symétrique en u et v. Il s'agit de la "distance p-gone" (un polygone
  régulier à p côtés) relative à la direction i (axe d'angle i*2𝜋/k)
  entre les points d'indice u et v, restreint au cône de visibilité
  d'angle w*(p-2)*𝜋/p (d'angle w*𝜋 si p est infini, c'est-à-dire si
  p<3), avec w=0...1 (voir aussi la définition du thetagone dans
  l'aide en ligne). Ici, k>0 est le nombre de directions. La fonction
  renvoie DBL_MAX si la distance est infinie ce qui est possible avec
  l'étape 1 de l'algorithme. L'algorithme est en O(1), notamment
  indépendant de p et k.

  Soient a_j (j=0...p-1) les sommets du p-gone P_i de rayon unité avec
  a_0=u et numérotés consécutivement en tournant dans le sense
  positif. Soit c le centre de P_i. Donc dist(u,c)=1, les a_j étant
  sur un cercle de rayon unité. On remarque que l'angle (u,a_j) est
  indépendant du rayon du p-gone, il ne dépant que de j. En fait,
  l'angle (a_j,u,a_{j+1}) vaut la moitié de l'angle (a_j,c,a_{j+1}),
  soit 𝜋/p. L'angle entre deux côtés consécutifs d'un p-gone vaut
  (p-2)*𝜋/p.

  L'algorithme de calcul pour distgone(u,v) est le suivant:

  1. Trouver la direction j tq (u,v) soit dans le cône de visibilité
     et dans la région [(u,a_j),(u,a_{j+1})[.  Si j n'existe pas,
     alors on renvoit une distance infinie. Si p est infini, a_j est
     simplement sur la droite (u,v).

  2. On calcule l'intersection v' entre les droites (u,v) et
     (a_j,a_{j+1}). Si p est infini, v'=a_j. L'intersection existe
     forcément. Eventuellement v est sur la droite (u,a_j).

  3. distgone(u,v)=dist(u,v)/dist(u,v').


  On pourrait sans doute utiliser la fonction plus simple suivante (à
  adapter car ne tient pas compte du cône de visibilité).

  def dist_polygon(p,q):
    """

    Distance defined by a regular k-gon oriented so that the first of
    the k isosceles triangles of the k-gon has a horizontal side,
    where k = NGON. So for k = 4, this is dist_L1(), not
    dist_Linf(). For k = 6, this is the hexagonal distance. In order
    to define a valid norm, NGON must be an even number.

    Explanation. First we calculate the norm of the difference vector
    v = p-q, which we express in polar coordinates rho(v) and
    arg(v). We reduce to the case where v falls within the first
    isosceles triangle by calculating arg(v)%(2𝜋/k). This vector is
    then projected onto the perpendicular bisector of the triangle
    using cos(t-arg(v)). Normalise the distance with the height of the
    triangle, which is cos(𝜋/k).

    """

    dx, dy = p[0]-q[0], p[1]-q[1] # coordinates of vector p-q
    t = pi/NGON # half-angle of a triangle
    return sqrt(dx*dx+dy*dy) * cos(t - (atan2(dy,dx)%(2*t))) / cos(t)

*/
{
  int j;
  double xu,xv,dxc,dxa,dxb,dxv;
  double yu,yv,dyc,dya,dyb,dyv;
  double hv,A,Ac,Aw;

  point const* pos=Q->xy->pos;
  xu=pos[Q->i].x,yu=pos[Q->i].y; // coordonnées de u
  xv=pos[Q->j].x,yv=pos[Q->j].y; // coordonnées de v
  Ac=(double)i*M_2xPI/k; // angle (u,c), c=centre de P_i
  dxc=cos(Ac),dyc=sin(Ac); // coordonnées du centre c dans le repère u

  dxv=xv-xu;dyv=yv-yu; // coordonnées de v dans repère u
  hv=hypot(dxv,dyv); // |v-u|=dist(u,v)
  if(hv==0) return 0; // si u,v ont les mêmes coordonnées

  /*
    Rappel: Si a et b sont deux vecteurs, alors le produit scalaire
    (dot product) est le réel a.b = xa*xb + ya*yb = |a|*|b|*cos(a,b),
    où |a|=hypot(xa,ya)=sqrt(xa^2 + ya^2). Notons aussi que
    |a|*|b|*sin(a,b) = det(xa,ya,xb,yb). Donc le signe de cos(a,b) est
    celui de xa*xb + ya*yb. Pour calculer sin(a,b) il faut faire une
    rotation de +𝜋/2 au vecteur a et calculer cos(a',b) où
    a'=(-ya,xa). Donc sin(a,b) = cos(a',b) = (-ya*xb + xa*yb) /
    (|a|*|b|). Et le signe de sin(a,b) est celui de xa*yb - ya*xb =
    det(xa,ya,xb,yb).
  */

  // Aw=demi-angle du cône de visibilité
  Aw=w*M_PI_2; // si p infini
  if(p>2) Aw *= (double)(p-2)/p; // si p est fini

  /*
    Il faut bien sûr que (u,v) soit dans le cône de visibilité. La
    bissectrice de ce cône est l'axe (u,c) et son angle est
    w*(p-2)𝜋/p (w*𝜋 si p infini). On note (w1,u,w2) le cône en
    question. Il faut que (u,v) soit entre (u,w1) (compris) et (u,w2)
    (non compris). Donc si sin(w1,u,v) < 0 ou si sin(w2,u,v) > 0 alors
    il n'existe pas de j (et donc on retourne une distance infinie).
  */

  A=Ac-Aw; // A=angle (c,w1)
  dxa=cos(A);dya=sin(A); // coordonnées de w1 relatif à u
  if(det(dxa,dya,dxv,dyv)<0) return DBL_MAX; // v avant w1

  A=Ac+Aw; // A=angle (c,w2)
  dxa=cos(A);dya=sin(A); // coordonnées de w2 relatif à u
  if(det(dxa,dya,dxv,dyv)>=0) return DBL_MAX; // v après ou sur w2

  /*
    Ici v est dans le cône de visibilité et donc la droite (uv)
    intersecte P_i en un point v'.
  */

  Ac -= M_PI; // Ac=Ac-𝜋

  /* Cas p infini */
  if(p<3){
    /*
      On raisone dans le repère u.  On pose c'=(dyc,-dxc),
      c'est-à-dire une rotation de -𝜋/2 de (u,v). On a |uc'|=1. On
      calcule l'angle A=(uv,uc'), en fait cos(A). On obtient v' en
      tournant autour de c d'un angle Ac-𝜋+2A ...
     */
    A=acos(det(dxv,dyv,dxc,dyc)/hv); // A=acos((dxv*dyc-dyv*dxc)/hv);
    A=Ac+2*A;
    dxa=dxc+cos(A);dya=dyc+sin(A);
    return hv/hypot(dxa,dya);
  }

  /*
    Cas p fini.  On cherche j de sorte qu'en tournant dans le sens
    positif, le vecteur (u,v) soit compris entre (u,a_j) (compris) et
    (u,a_{j+1}) (non compris). La droite (u,v) intersecte le segment
    [a_j, a_{j+1}[. L'indice j recherché est l'entier tq: (j-1)*𝜋/p <=
    angle(a_1,u,a_j) < j*𝜋/p. Et donc, j=1+floor{acos(a_1,u,v)/(𝜋/p)}.
  */

  double const Ap=M_2xPI/p; // valeur souvent utilisée
  A=Ac+Ap; // angle (c,a_1)
  dxa=dxc+cos(A);dya=dyc+sin(A); // coordonnées de a_1 relatif à u

  // Aw=cos(a_1,u,v) = (a_1-u).(v-u) / dist(a_1,u)*dist(u,v)
  Aw=det(dxa,-dya,dyv,dxv)/(hypot(dxa,dya)*hv);
  j=(int)((acos(Aw)*(double)p)/M_PI); // en fait, la variable j vaut "j-1"
  A += Ap*j; // angle (c,a_j): on part de a_1, donc on décale de j-1 cônes
  dxa=dxc+cos(A);dya=dyc+sin(A); // coordonnées de a_j relatif à u
  A += Ap; // angle (c,a_{j+1})
  dxb=dxc+cos(A)-dxa;dyb=dyc+sin(A)-dya; // vecteur (a_j,a_{j+1})

  /*
    Calcule l'unique intersection entre la droite Dv définie par le
    vecteur (u,v) et la droite Dj définie par le vecteur
    (a_j,a_{j+1}). Dans le repère u, les équations sont:

    Dv: dyv*X - dxv*Y = 0
    Dj: dyb*X - dxb*Y = B avec B=dxa*dyb-dxb*dya

    car a_j=(dxa,dya) appartient à Dj.
    L'intersection (x0,y0) est (dans le repère u):
    en faisant dxv*Dj-dxb*Dv, on a: x0=dxv*B/(dxv*dyb-dxb*dyv)=dxv*A
    en faisant dyb*Dv-dyv*Dj, on a: y0=dyv*B/(dxv*dyb-dxb*dyv)=dyv*A
  */
  A=det(dxa,dya,dxb,dyb)/det(dxv,dyv,dxb,dyb);
  return hv/hypot(dxv*A,dyv*A);
}


void name_vector(string S, int const* R, int n, cstring sep, cstring par, int d, cstring f)
/*
  Écrit dans S les n premiers entiers du tableau R avec le format f (pour printf,
  en général "%d"). Les éléments sont séparés par la chaîne "sep". "par" peut être
  soit vide soit contenir deux caractères qui vont être placés tout autour du
  résultat. Si d>0, les chiffres de R sont écrits dans le sens croissant des indices
  (vers la droite), sinon c'est dans le sens des indices décroissant (sens normal
  des nombres).

  Ex: R={3,6,1}, n=3, f="%d".
   si d=1, sep="," et par="{}" alors S="{3,6,1}"
   si d=1, sep="-" et par=""   alors S="3-6-1"
   si d=1, sep=""  et par=""   alors S="361"
   si d=0, sep=""  et par=""   alors S="163"
*/
{
  int i,b,c;
  int p=(par[0]!='\0')? 1:0; // p=0 ou 1=nombre de caractères écrits dans S

  if(d>0) c=1,i=0,b=n;
  else c=-1,i=n-1,b=-1;

  // parcourt R dans un sens ou l'autre
  S[0]='\0'; // vide la chaîne S
  while(i!=b){
    p+=snprintf(S+p,NAMEMAX-p,f,R[i]);
    if (p>NAMEMAX) FatalError(GGERR_VERTEX_NAME_OR_ID_TOO_BIG);
    i += c;
    if(i!=b) p+=sprintf(S+p,"%s",sep);
  }

  // met les parenthèses ?
  if(par[0]!='\0'){
    S[0]=par[0];
    S[p]=par[1];
    S[p+1]='\0';
  }
}

void name_base(string S, int u, int b, int n, cstring sep, cstring par, int d)
/*
  Comme name_vector(...,n,sep,par,d,"%d") sauf que S est l'écriture de
  l'entier u écrit en base b. Si n<=0, alors on calcule n comme étant
  le nombre chiffres pour écrire u en base b. Autrement dit, u sera
  écrit dans ce cas sur un nombre variable de chiffres.

  Ex: u=361, b=10 et d=0.
   si n=3, sep="," et par="{}" alors S="{3,6,1}"
   si n=4, sep="-" et par=""   alors S="0-3-6-1"
   si n=4, sep=""  et par=""   alors S="0361"
   si n=0, sep=""  et par=""   alors S="361"
*/
{
  if(b<2) return;
  int R[NAMEMAX],i=0;
  do R[i++]=u%b, u/=b; while(u>0); // écrit au moins un chiffre
  if(n<=0) n=i; // n=i=nombre chiffres écrits dans R
  else for(;i<n;++i) R[i]=0; // sinon remplit le reste avec des 0
  name_vector(S,R,n,sep,par,d,"%d");
}
