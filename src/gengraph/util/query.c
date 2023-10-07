#include "query.h"
#include "math.h"
#include "../graphs/common.h"
#include "../xy.h"
#include <gengraph-cli/settings.h>


double Norme_dxy(query const* Q, double dx, double dy)
/*
  Calcule la longueur du vecteur de coordonnées (dx,dy) selon la norme
  définie par Q->norm. Renvoie NORM_FAIL si aucune norme n'a été trouvée
  (ce qui en principe ne devrait jamais arriver).

  Principe pour le calcul de NORM_POLY: On considère un polygone
  convexe régulier centré sur l'origine de cercle inscrit de rayon
  unité et orienté de sorte que son côté le plus à droit soit
  vertical. Ce côté est numéroté 0, les autres successivement en
  tournant vers la gauche 1,2,...,(Q->normPoly)-1. Notez que
  Q->normPoly>=3. Tout d'abord on cherche le numéro i du côté du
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
  switch(Q->norm){
  case NORM_L1:   return (dx+dy);       // norme L1
  case NORM_L2:   return hypot(dx,dy);  // norme L2
  case NORM_LMAX: return fmax(dx,dy);   // norme Lmax
  case NORM_LMIN: return fmin(dx,dy);   // norme Lmin
  case NORM_POLY:;                      // norme polygonale
    double const p0=M_2xPI/Q->normPoly;    // NB: ici Q->normPoly>=3
    double const a=atan2(dy,dx);
    return hypot(dx,dy)*cos(a-p0*floor(a/p0+0.5));
  case NORM_HYPER: return 2*atanh(hypot(dx,dy)); // norme hyperbolique
  default: return NORM_FAIL;            // norme indéterminée
  }
}

double dist_ij(query const* Q)
/*
  Calcule la distance entre les points (Q->pos[Q->i].x,Q->pos[Q->i].y)
  et (Q->pos[Q->j].x,Q->pos[Q->j].y) selon la norme définie par Q->norm
  (voir Norme_dxy).  Il faut faire attention que la norme n'est pas
  toujours symétrique en i et j, comme pour NORM_POLY avec p impair.

  Pour la distance hyperbolique, on ne fait pas appel à la norme qui
  n'est définie que pour un vecteur depuis l'origine, pas pour une
  différence de points. Aussi les points doivent être situés à
  l'intérieur du disque unité centré sur l'origine, sinon il peut y avoir
  une division par 0 (si un des points est situé sur le cercle) ou la
  valeur renvoyée peut être négative.
*/
{
  point *pos=Q->pos;
  int i=Q->i, j=Q->j;
  double i_x=pos[i].x, i_y=pos[i].y, j_x=pos[j].x, j_y=pos[j].y;
  if(Q->norm==NORM_HYPER){
    double const
      u=i_x*i_x+i_y*i_y, v=j_y*j_x+j_y*j_y, // FIXME : trois y et un seul x ? Y a-t-il une raison ?
      dx=i_x-j_x, dy=i_y-j_y;
    return acosh(1.+2.*(dx*dx+dy*dy)/(1.-u*u)/(1.-v*v));
  }
  return Norme_dxy(Q,fabs(i_x-j_x),fabs(i_y-j_y));
}


double distgone(query const* Q, int i, int p, int k, double w)
/*
  Calcule la distance P_i(u,v) entre les points u=(Q->pos[Q->i].x,
  Q->pos[Q->i].y) et v=(Q->pos[Q->j].x, Q->pos[Q->j].y). Elle n'est pas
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

*/
{
  int j;
  double xu,xv,dxc,dxa,dxb,dxv;
  double yu,yv,dyc,dya,dyb,dyv;
  double hv,A,Ac,Aw;

  xu=Q->pos[Q->i].x,yu=Q->pos[Q->i].y; // coordonnées de u
  xv=Q->pos[Q->j].x,yv=Q->pos[Q->j].y; // coordonnées de v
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



int free_pos(query* Q)
/*
  Routine permettant de libérer les tableaux Q->pos, SETT.xSeed, ...

  La fonction devrait toujours être exécutée dans une fonction
  d'adjacence avec Q->code=QUERY_END. Renvoie 0 si tout s'est bien
  passé, 1 sinon.
*/
{
  free(Q->pos), Q->pos=NULL;
  free(SETT.xSeed); free(SETT.ySeed);
  SETT.xSeed=SETT.ySeed=NULL;
  return 0;
}


int adjacency_rep(query* Q)
/*
  Fonction d'adjacence entre Q->i et Q->j commune à beaucoup de
  graphes. Elle est basée sur une k-orientation, chaque sommet u ayant
  une liste d'au plus k voisins stockés dans Q->rep[u][0..k[ où
  k=|Q->k|. Cette k-orientation peut comprendre des boucles et des
  arcs symétriques.

  Le résultat, renvoyé dans Q->a, dépend de Q->directed : si le graphe
  doit être non orienté (Q->directed faux), alors on fait un double
  test. La fonction modifie Q->a et renvoie toujours 0. On n'arrête le
  parcours de Q->rep[Q->i][t] que lorsque t=Q->k-1. Si Q->k<0, on
  arrête le parcours à la première valeur <0 rencontrée ou si
  t=|Q->k|-1.
*/
{
  bool const b=(Q->k<0);
  int const k=abs(Q->k);

  // cherche j dans rep[i]
  for(int t=0;t<k;t++){
    if(Q->rep[Q->i][t]<0){ if(b) break; }
    else if(Q->rep[Q->i][t]==Q->j) RET_a(1);
  }
  if(Q->directed) RET_a(0); // on s'arrête là si orienté

  // cherche i dans rep[j] si non orienté
  for(int t=0;t<k;t++){
    if(Q->rep[Q->j][t]<0){ if(b) break; }
    else if(Q->rep[Q->j][t]==Q->i) RET_a(1);
  }
  RET_a(0);
}

int graph_rep(query* Q)
/*
  Construit Q->G d'après la représentation implicite Q->rep, comme
  utilisée dans adjacency_rep(Q). Renvoie 0 si tout s'est bien passé
  et 1 si Q->G existait déjà (non NULL). On recopie essentiellement
  Q->rep[u] dans Q->G->L[u] en sautant les valeurs <0 (père non
  existant).
*/
{
  if(Q->G!=NULL) return 1; // il y a déjà un graphe

  bool const b=(Q->k<0);  // vrai si mode "-1"
  int const k=abs(Q->k); // taille de Q->rep[u]
  int const n=Q->n;      // nombre de sommets

  Q->G=new_graph(n);
  Q->G->sym=false; // les listes de G ne sont pas a priori symétriques

  for(int u=0;u<n;u++){ // pour chaque sommet
    // détermine le degré de u (d) et la taille de sa liste « rep » (c)
    int c,d;
    if(b){
      for(c=0; c<k && Q->rep[u][c]>=0; c++);
      d=c;
    }else{
      d=0;
      for(c=0; c<k; c++) if(Q->rep[u][c]>=0) d++;
    }
    Q->G->d[u]=d;

    // alloue G->L[u]
    ALLOC(Q->G->L[u],d);

    int i=0;
    for(int j=0;j<c;j++){
      int v=Q->rep[u][j]; // v=j-ième voisin ; les voisins <0 sont sautés
      if(v>=0) Q->G->L[u][i++]=v; // ajoute le voisin v
    }
  }

  return 0;
}

int free_rep(query* Q)
/*
  Routine permettant de libérer le tableau Q->rep. Renvoie 0 si tout
  s'est bien passé, 1 sinon.
*/
{
  free(Q->rep);
  Q->rep=NULL;
  Q->k=0;
  return 0;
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
    p+=snprintf(S+p,NAME_MAX-p,f,R[i]);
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
  else for(;i<n;i++) R[i]=0; // sinon remplit le reste avec des 0
  name_vector(S,R,n,sep,par,d,"%d");
}
