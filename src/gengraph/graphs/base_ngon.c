#include "common.h"
#include "../util/math.h"
#include "../xy.h"


int ngon(query* Q)
/*
  Utilise i<j.

  codage de x:
  - bit-0 (x&1): AC connecté à A
  - bit-1 (x&2): BC connecté à B
  - bit-2 (x&4): carré
  - bit-3 (x&8): asymétrie
*/
{
  int const p=Q->param.i[0];
  int c=Q->param.i[1];
  int const x=Q->param.i[2];

  switch(Q->code){

  case QUERY_INIT:
    if(x==-1){
      if(p<3) RET_n(0);
      SET_n(p); // n=p
    }
    if(x==-2){
      if(p<1) RET_n(0);
      SET_n(3*p); // n=3p
    }
    if(x>=0){
      // il faut c dans [0,p/2] et p>=1
      if((c<0)||(c>p/2)||(p<1)) RET_n(0);
      if((x<0)||(x>15)) RET_n(0);
      if(x&4) SET_n(4*p); // n=4p
      else SET_n(3*p); // n=3p
    }

    // donne des coordonnées aux points
    REALLOC(Q->xy->pos,Q->n);
    double const t=M_2xPI/Q->n;
    double a=0;
    for(int i=0;i<Q->n;++i){
      Q->xy->pos[i].x=cos(a);
      Q->xy->pos[i].y=sin(a);
      a += t;
    }
    return 0;

  case QUERY_ADJ:;
    int const n=Q->n;
    int u=Q->i;
    int v=Q->j;

    // teste le cycle
    if((v==u+1)||((v==n-1)&&(u==0))) RET_a(true);

    // triangulation à trois fans
    if(x==-1){
      if((v==c)||(u==n-c)) RET_a(true);
      if((u==0)&&(v==n-c)) RET_a(true);
      if((u==0)&&(c<v)&&(v<n-c)) RET_a(true);
      RET_a(false); // u,v non adjacents
    }

    int const p2=2*p; // p2=2p
    int const p3=3*p; // p3=3p
    int s=0; // vrai si asymétrique

    // diagonale du carré central
    if((u==0)&&(x&4)&&(v==p2)) RET_a(true);

    // on se ramène à u<v dans l'intervalle [0,p]
    for(;;){
      if((u<p)&&(v<=p)) break;                               // intervalle [0,p]
      if((p<=u)&&(u<p2)&&(v<=p2)){ u-=p; v-=p; s=1; break; } // intervalle [p,2p]
      if((p2<=u)&&(u<p3)&&(v<=p3)){ u-=p2; v-=p2; break; }   // intervalle [2p,3p]
      if(p3<=u){ u-=p3; v-=p3; s=1; break; }                 // intervalle [3p,n]
      if(u==0){ // cas particulier avec u=0
        if((x&4)&&(x>=0)){
          if(v>=p3){ u=v-p3; v=p; s=1; break; }              // intervalle [3p,n]
        }else if(v>=p2){ u=v-p2; v=p; break; }               // intervalle [2p,n]
      }
      RET_a(false); // u,v non adjacents
    }
    // ici u<v dans [0,p]

    // triangulation récursive
    if(x==-2){
      int k=1;
      if(v==p){ // si v=p -> v = puissance de 2 >=v
        while(v>k) k<<=1;
        v=k;
      }
      k=1;
      int const w=v-u;
      while(w>k) k<<=1;
      if((w==k)&&(v%k==0)) RET_a(true);
      RET_a(false); // u,v non adjacents
    }

    if((u==0)&&(v==p)) RET_a(true); // grand triangle ou carré
    if((x&8)&&s) c=p-c; // asymétrie

    int const A=x&1; // vrai si étoile depuis A
    int const B=x&2; // vrai si étoile depuis B

    if(v<=c){ // si u,v dans [A,C]
      if(A) RET_a(u==0); // étoile depuis A
      RET_a(v==c);       // étoile depuis C
    }
    if(u>=c){ // si u,v dans [C,B]
      if(B) RET_a(v==p); // étoile depuis B
      RET_a(u==c);       // étoile depuis C
    }
    RET_a(false);
  }

  return 1; // fin anormale
}


int ngon2(query* Q)
/*
  À FINIR (TODO)

      ngon2 s l_1 … l_k

         Triangulation d'un n-gon régulier ayant des demi-lunes
         périphériques de longueurs l_1,...,l_k. Le paramètre s est un
         mot binaire de longueur 2(k-1) et les l_i sont des entiers
         signés non nuls. La triangulation de chaque demi-lune est une
         étoile (d'une extrémité vers toutes les autres) dont le centre
         dépend du signe de chaque l_i. Elle est formée d'une
         triangulation d'un k-gon décrit par un mot binaire s=011010 de
         longueur 2k. Puis chaque arête est remplacée par une demi-lune
         triangulée en étoile qui va vers le point suivant si l_i>0 et le
         point précédent si l_i<0. Le nombre total de sommets est la
         somme des |l_i|.

         Ce graphe est plus général que ''ngon'' et c'est un graphe
         géométrique.

  Utilise i<j.

  paramètres:
  Q->param.i[0] = s = nombre de segments, ex: 3
  Q->param.s[0] = mot binaire de longueur 2(s-1), ex: "1100"
  Q->param.i[i] = nombre d'arêtes du segment entre les points C_{i-1} et C_i, i=1..s
    si >=0, étoile dans le segment i depuis C_{i-1}
    sinon, étoile dans le segment i depuis C_i

  Une demi-lune [A,B] découpée en s segments [C_{i-1},C_i] avec A=C_0
  et B=C_s.
*/
{
  int const s=Q->param.i[0];
  int i,p;

  switch(Q->code){

  case QUERY_INIT:
    p=0;
    for(i=1;i<=s;++i) p += Q->param.i[i];
    SET_n(3*p);

    // donne des coordonnées aux points
    REALLOC(Q->xy->pos,Q->n);
    double const t=M_2xPI/Q->n;
    double a=0;
    for(i=0;i<Q->n;++i){
      Q->xy->pos[i].x=cos(a);
      Q->xy->pos[i].y=sin(a);
      a += t;
    }
    return 0;

  case QUERY_ADJ:;
    int const n=Q->n;
    p=n/3;
    int u=Q->i;
    int v=Q->j;

    // teste le cycle
    if((v==u+1)||((v==n-1)&&(u==0))) RET_a(true);

    int const p2=2*p; // p2=2p

    // on se ramène à u<v dans l'intervalle [0,p]
    for(;;){
      if((u<p)&&(v<=p)) break;                               // intervalle [0,p]
      if((p<=u)&&(u<p2)&&(v<=p2)){ u-=p; v-=p; break; }      // intervalle [p,2p]
      if((p2<=u)&&(u<n)&&(v<=n)){ u-=p2; v-=p2; break; }     // intervalle [2p,3n]
      RET_a(false); // u,v non adjacents
    }

    // ici u<v dans [0,p]

    RET_a(false);
  }

  return 1; // fin anormale
}
