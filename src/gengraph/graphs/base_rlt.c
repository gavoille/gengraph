#include "common.h"
#include "../util/misc.h"
#include "../util/math.h"
#include "../util/sort.h"
#include "../xy.h"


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


bool SegmentsColinInters(point p1, point q1, point p2, point q2)
/*
  Renvoie vrai ssi les segments [p1,q1] et [p2,q2] sont colinéaires
  et s'intersectent. Pour cela, il faut avoir :
  - det(q1-p1,p2-p1)=0 ;
  - det(p2-p1,q2-p1)=0 ;
  - p2 ou q2 dans [p1,q1], ou bien p1 ou q1 dans [p2,q2].
*/
{
  if (det(q1.x - p1.x, q1.y - p1.y, p2.x - p1.x, p2.y - p1.y) != 0. ||
      det(p2.x - p1.x, p2.y - p1.y, q2.x - p1.x, q2.y - p1.y) != 0.) {
    return false;
  }

  double const dp2 = det(q1.x - p1.x, q1.y - p1.y, p2.x - p1.x, p2.y - p1.y); // p2 au-dessus de (p1q1) ?
  double const dq2 = det(q1.x - p1.x, q1.y - p1.y, q2.x - p1.x, q2.y - p1.y); // q2 au-dessus de (p1q1) ?
  double const dp1 = det(q2.x - p2.x, q2.y - p2.y, p1.x - p2.x, p1.y - p2.y); // p1 au-dessus de (p2q2) ?
  double const dq1 = det(q2.x - p2.x, q2.y - p2.y, q1.x - p2.x, q1.y - p2.y); // q1 au-dessus de (p2q2) ?

  // est-ce que C est dans ]AB[ ?
  #define IS_IN(C, A, B) \
    (min(A.x, B.x) <= C.x && C.x <= max(A.x, B.x) && min(A.y, B.y) <= C.y && C.y <= max(A.y, B.y))

  if (dp2 == 0 && IS_IN(p2, p1, q1)) return true; // p2 dans ]p1q1[
  if (dq2 == 0 && IS_IN(q2, p1, q1)) return true; // q2 dans ]p1q1[
  if (dp1 == 0 && IS_IN(p1, p2, q2)) return true; // p1 dans ]p2q2[
  if (dq1 == 0 && IS_IN(q1, p2, q2)) return true; // q1 dans ]p2q2[

  #undef IS_IN

  return false;
}


point GetLinesIntersection(point p1, point q1, point p2, point q2)
/*
  Retourne le point d'intersection de deux droites passant
  respectivement par (p1,q1) et (p2,q2), en supposant qu'elles
  ne sont pas parallèles.
*/
{
  point p2p1 = { p1.x - p2.x, p1.y - p2.y }, // vecteurs pour calculer les produits vectoriels
    p2q1 = { q1.x - p2.x, q1.y - p2.y },
    p2q2 = { q2.x - p2.x, q2.y - p2.y };
  double prod1 = p2p1.x * p2q2.y - p2p1.y * p2q2.x, // produits vectoriels par le troisième vecteur
    prod2 = p2q1.x * p2q2.y - p2q1.y * p2q2.x;
  return (point){
    q1.x + (q1.x - p1.x) / (prod1 / prod2 - 1.),
    q1.y + (q1.y - p1.y) / (prod1 / prod2 - 1.),
  };
}


int rlt(query* Q)
/*
  Utilise loaded().

  Pour simplifier, on prend V = [0,2p[ x [0,2q[ comme ensemble de
  points de la grille, c'est-à-dire les couples (i,j) avec i et j
  pairs. On en déduit que l'ensemble M des points milieu est [0,2p-1[
  x [0,2q-1[ \ V, c'est-à-dire des points qui ont au moins une
  coordonnées impaires.

  Pour chaque point milieu R, il faut prendre tous les points A
  possibles de la grille et vérifier que le point B symétrique de A
  selon R est dans la grille, que l'arête résultante (le segment [AB])
  soit de la bonne longueur (<=d) et n'intersectent aucune autre arête
  déjà en place dans E.
*/
{
  switch(Q->code){

  case QUERY_INIT:{
    int const p=Q->param.i[0],
      q=Q->param.i[1];
    if((p<=0)||(q<=0)) RET_n(0);
    Q->n=p*q;

    int d=Q->param.i[2];
    if(d<0) d=2*Q->n; // d=+∞
    d=2*d-1; // d=1->1, d=2->3, d=3->5, etc.

    int const m=(2*p-1)*(2*q-1)-p*q; // m=nombre d'arêtes=nombre de points dans M
    int const mod2=(~1); // mask (avec &) pour entier pair inférieur

    // t=nombre de points maximum que l'on peut mettre dans L
    int t=(p&1); t=(p==1)? 1 : p*(q-t)/2+t;

    NALLOC(int,M,2*m); // M=liste de points milieu de chaque arête
    NALLOC(int,E,4*m); // E=liste des segments [AB] qui sont des arêtes
    NALLOC(int,L,2*t); // L=liste des points A possibles pour un point R de M
    Q->G=new_graph(Q->n); // NB: les degrés sont nuls

    int i,j,k,u,v;
    int Ri,Rj,i0,i1,j0,j1,di,dj;
    point A,B,E0,E1;
    int nM=0;
    int nE=0;
    int nL;

    // initialise les points de M
    if(d) // si d=0, il faut nM=0
      for(i=0;i<2*p-1;i++)
        for(j=0;j<2*q-1;j++)
          if((i&1)||(j&1)) M[nM++]=i,M[nM++]=j; // au moins une coord. impaire

    while(nM){ // tant que M n'est pas vide (et d<>0)
      t=randomu_r(&Q->rng,nM)&mod2; // position (paire) aléatoire
      Ri=M[t],Rj=M[t+1]; // R=(Ri,Rj) points aléatoire de M
      M[t+1]=M[--nM],M[t]=M[--nM]; // supprime R de M

      // détermine la liste L des points A=(i,j) possibles pour R. Il
      // faut R milieu de [AB] donc B=2R-A, A et B dans [0,2p-1[ x
      // [0,2q-1[, et aussi que ]AB[ ne soit pas trop grand et ne
      // contienne aucun point entier à part R. Pour cela, il suffit
      // que les coordonnées de (R-A) soient premières entre elles. A
      // cause des symétries, seuls certains points A doivent être
      // testés dans le rectangle [i0,i1]x[j0,j1] comme suit:
      if(Rj<q) j0=0,j1=Rj&mod2; else j0=(Rj+1)&mod2,j1=2*q-2;
      if(Ri<p) i0=0,i1=2*Ri; else i0=2*Ri-2*p+2,i1=2*p-2;

      nL=0;
      for(i=i0;i<=i1;i+=2){
        A.y=i;B.y=2*Ri-i;di=abs(i-Ri);
        for(j=j0;j<=j1;j+=2){
          dj=abs(j-Rj);
          if((j==Rj)&&(i>Ri)) continue; // AR même colonne et A au-dessus
          if((j==Rj)&&(di>1)) continue; // AR même colonne et A,R pas voisins
          if((i==Ri)&&(dj>1)) continue; // AR même ligne et A,R pas voisins
          if(max(di,dj)>d) continue; // [AR] est trop long
          if(pgcd(di,dj)!=1) continue; // ]AR[ contient un point entier
          A.x=j;B.x=2*Rj-j;
          // est-ce que ]AB[ intersecte une arête de E ?
          for(k=0;k<nE;k+=4){ // pour toutes les arêtes e=(E0,E1) de E
            E0.y=E[k+0],E0.x=E[k+1];
            E1.y=E[k+2],E1.x=E[k+3];
            if(SegmentsInters(A,B,E0,E1)) break; // si intersection
          }
          if(k<nE) continue; // A n'est pas bon: suivant
          L[nL++]=i,L[nL++]=j; // ajoute A=(i,j) à L
        }
      }

      // choisit un point A de L, met à jour le degré des sommets A et
      // B, et met l'arête correspondante dans E
      t=randomu_r(&Q->rng,nL)&mod2; // position (paire) aléatoire
      u=(   L[t]/2)*q + (   L[t+1]/2); // u=numéro du sommet de A
      v=(Ri-L[t]/2)*q + (Rj-L[t+1]/2); // v=numéro du sommet de B
      Q->G->d[u]++;
      Q->G->d[v]++;
      E[nE++]=L[t],E[nE++]=L[t+1]; // A
      E[nE++]=2*Ri-L[t],E[nE++]=2*Rj-L[t+1]; // B
    }

    // copie les arêtes de E dans Q->G
    for(u=0;u<Q->G->n;u++) ALLOC(Q->G->L[u],Q->G->d[u]); // alloue les listes
    DegreesZero(Q->G); // pour AddEdge()
    for(k=0;k<nE;k+=4){
      u=(E[k+0]/2)*q + (E[k+1]/2); // u=numéro du sommet de A
      v=(E[k+2]/2)*q + (E[k+3]/2); // v=numéro du sommet de B
      AddEdge(Q->G,u,v); // ajoute l'arête u-v
    }

    // fin
    free(M);
    free(E);
    free(L);
    break;
  }
  }

  return loaded(Q);
}


int mikado(query* Q)
/*
  À FINIR (TODO)

  mikado n: graphe planaire aléatoire généré par le processus
  suivant. On tire au hasard n segments de lignes dans le plan. Les
  sommets sont les intersections et les extrémités des segments, et
  les arêtes sont les sous-segments lorsque les sommets sont supprimés
  (c'est-à-dire les sous-segments en deux sommets consécutifs d'un
  même segment). Tout graphe planaire sans sommet isolé peut être
  généré par ce procédé, chaque segment étant précisément une
  arête. C'est un graphe géométrique. Pour le dessiner, il suffit de
  dessiner les segments, puis d'ajouter les intersections. On pourrait
  avoir la variante, mikado -n, où toutes les extrémités des segments
  (les sommets de degré 1) ont été supprimées. Le nombre maximum de
  sommets est (n+1)*(n+2)/2-1 et n*(n-1)*25/216 + 2n en moyenne (pour
  un tirage uniforme dans [0,1]^2). Dans le tirage, il ne peut y avoir
  deux segments colinéaires s'intersectant.

  Comme une ligne coupe au plus toutes les autres, le nombre de
  sommets maximum vérifie Nmax(n) = Nmax(n-1) + (n+1) avec Nmax(1)=2
  car un segment a deux extrémités qui sont des sommets. Cela fait
  Nmax(n) = 2 + 3 + ... + n + (n+1) = (n+1)*(n+2)/2-1. En moyenne le
  nombre de sommets est binom(n,2)*1/3*p(4) = n(n-1)*25/216 où
  p(4)=(5/6)^2 est la probabilité d'avoir 4 points en position
  convexe. En effet, étant donnés 4 points A,B,C,D en position
  convexe, exactement une paire de segments sur ces 4 points peut
  s'intersecter parmi les 3 cas suivants: soit AB intersecte CD, soit
  AC intersecte BD, soit AD intersecte BC. En position non convexe
  aucune intersection n'est possible. En passant, la probabilité
  d'avoir n points du carré en position convexe vaut p(n) =
  (binom{2(n-1)}{n-1}/n!)^2 [Valtr95].
*/
{
  int const n = Q->param.i[0];

  typedef struct { // données sur les sommets
    int seg1, pos1; // numéro du segment 1, numéro sur ce segment
    int seg2, pos2; // numéro du segment 2, numéro sur ce segment (si extrémité : pas de segment 2, -1)
  } vdata;

  switch (Q->code) {
  case QUERY_INIT: {
    int p = 2 * n; // p=nombre de points, n=nombre de segments
    // tirage de 2n points qui doit être valide : il ne faut pas deux
    // segments colinéaires s'intersectant.
    SET_n(p);
    gen_points: {
      InitXY(Q);
      for (int i = 1; i < n; ++i) { // pour chaque paire {i,j} de segments
        point const A = Q->xy->pos[i * 2];
        point const B = Q->xy->pos[i * 2 + 1];
        for (int j = 0; j < i; ++j) {
          point const C = Q->xy->pos[j * 2];
          point const D = Q->xy->pos[j * 2 + 1];
          if (SegmentsColinInters(A, B, C, D)) goto gen_points;
        }
      }
    }

    // ajout des intersections
    int const m = (n + 1) * (n + 2) / 2; // nombre maximum de points
    NALLOC(double, posOnSegment, m * 2); // pour chaque intersection, deux fractions représentant sa position sur les segments
    NALLOC(int, nbInters, n); // pour chaque segment, le nombre d'intersections trouvées
    NALLOC2B(int, intersections, n, n - 1); // pour chaque segment, la liste des intersections trouvées
    NALLOC(vdata, v, m); // données sur les sommets
    REALLOC(Q->xy->pos, m);
    for (int i = 1; i < n; ++i) { // pour chaque paire {i,j} de segments
      point const A = Q->xy->pos[i * 2];
      point const B = Q->xy->pos[i * 2 + 1];
      for (int j = 0; j < i; ++j) {
        point const C = Q->xy->pos[j * 2];
        point const D = Q->xy->pos[j * 2 + 1];
        if (SegmentsInters(A, B, C, D)) {
          point E = GetLinesIntersection(A, B, C, D);
          Q->xy->pos[p] = E;
          v[p].seg1 = i;
          posOnSegment[p] = E.x != A.x ? E.x / (B.x - A.x) : E.y / (B.y - A.y);
          v[p].seg2 = j;
          posOnSegment[m + p] = E.x != C.x ? E.x / (D.x - C.x) : E.y / (D.y - C.y);
          intersections[i][nbInters[i]] = p;
          ++nbInters[i];
          intersections[j][nbInters[j]] = m + p;
          ++nbInters[j];
          ++p;
        }
      }
    }
    SET_n(p);

    // écriture de l'ordonnancement des points
    REALLOC(Q->xy->pos, p);
    REALLOC(v, p);
    for (int i = 0; i < n; ++i) {
      v[i * 2] = (vdata){ i, 0, -1, -1 };
      v[i * 2 + 1] = (vdata){ i, nbInters[i] + 1, -1, -1 };
      QSORT(intersections[i], nbInters[i], fcmp_tabdbl(posOnSegment));
      for (int j = 0; j < nbInters[i]; ++j) {
        int k = intersections[i][j] % m;
        if (intersections[i][j] < m) {
          v[k].pos1 = j + 1;
        } else {
          v[k].pos2 = j + 1;
        }
      }
    }
    free(intersections);
    free(nbInters);
    free(posOnSegment);
    Q->data = v;

    return 0;
  }

  case QUERY_ADJ: {
    vdata const * v = Q->data;
    vdata v1 = v[Q->i], v2 = v[Q->j];
    if (v1.seg1 == v2.seg1) RET_a(abs(v1.pos1 - v2.pos1) == 1);
    if (v1.seg1 == v2.seg2) RET_a(abs(v1.pos1 - v2.pos2) == 1);
    if (v1.seg2 == v2.seg1) RET_a(abs(v1.pos2 - v2.pos1) == 1);
    if (v1.seg2 == v2.seg2) RET_a(abs(v1.pos2 - v2.pos2) == 1);
    RET_a(false);
  }
  }

  return 1;
}
