#include "common.h"
#include "../comput/misc.h"
#include "../comput/math.h"


int squashed(query* Q)
/*
  rep[i][0..k[: mot du sommet i sur {0,1,2} où la lettre '2'
  remplace le symbole '*'.

  Valeur expérimentale de connectivité pour p=1/3:

   n | 50 | 100 | 200 | 300 | 1000 | 10000 |
  ---o----o-----o-----o-----o------o-------o
   k |  4 |  15 |  18 |  19 |   22 |    28 |

  La probabilité que la distance de Hamming entre deux lettres soit
  non-nulle est q=2((1-q)/2)^2. C'est la probabilité d'avoir 0-1 ou
  1-0. Donc, la probabilité d'arête P_e que deux mots donnés soient
  voisins est

            P_e = 2kq (1-q)^{k-1} = 2q/(1-q) k*(1-q)^k

  C'est en effet deux fois celle de l'arc u->v, c'est-à-dire k*q (la
  distance est 1 à l'une des k positions) et (1-q) pour les k-1
  autres. Par analogie avec les graphes d'Erdos-Reny, lorsque P_e >
  ln(n)/n, alors le graphe est connexe. On a:

  P_e > ln(n)/n  <=>  k*(1-q)^k > ((1-q)/(2q))*ln(n)/n
                 <=>  k*ln(1-q)*e^(k*ln(1-q)) < ln(1-q)*((1-q)/(2q))*ln(n)/n
                 <=>  k*ln(1-q) < W( ln(1-q)*((1-q)/(2q))*ln(n)/n )
                 <=>  k < W(...)/ln(1-q)

  où W(x) est la fonction W de Lambert. Elle vérifie:

            W(x)=y  <=> x=y*e^y

  Elle est croissante pour x>=-1/e. W(-1/e)=-1, W(0)=0, W(e)=1. Si
  x>=e, alors A(x) + (1/2)*B(x) <= W(x) <= A(x) + (e/(e-1))*B(x) où
  A(x)=ln(x)-ln(ln(x)) et B(x)=ln(ln(x))/ln(x). En fait, pour x>=e,

            W(x) ~ ln(x) - ln(ln(x)) + ln(ln(x))/ln(x).

  Si 0<x<1, alors W(1)*x < W(x) < x avec
  W(1) = 0.5671432904097838729999686622... la constante Omega.
*/
{
  int k=Q->param.i[1];
  int u,t;

  switch(Q->code){

  case QUERY_NAME:{
    if(k>GG_NAME_MAX) FatalError(GGERR_VERTEX_NAME_OR_ID_TOO_BIG);
    Q->name[0]='\0';
    t=0;
    int (*rep)[k]=Q->data;
    while(k--)
      if(rep[Q->i][k]==2) t += sprintf(Q->name+t,"%c",'*');
      else t += sprintf(Q->name+t,"%d",rep[Q->i][k]);
    return 0;
  }

  case QUERY_INIT:{
    SET_n(Q->param.i[0]);
    double p=Q->param.d[0]; // proba d'avoir '*'
    if(k<0){ // valeur par défaut pour k
      if((p==0)||(p==1)) RET_n(0); // il faut 0<p<1
      double q=(1-p)/2; q=2*q*q; // on veut: q = 2*((1-p)/2)^2;
      double x=log(1-q)*((1-q)/(2*q))*log(Q->n)/Q->n;
      // on veut: k > W(x)/ln(1-q)
      //printf("x=%lf\n",x);
      x=max(-1/GG_E,x); // on force x>=-1/e
      // calcule une borne sup sur W(x)
      // si x<e, W(x)>W(1)*x, sinon W(x) >= ln(x) - ln(ln(x)) + 0.5*ln(ln(x))/ln(x)
      if(x<GG_E) x*=0.5671;
      else{
        x=log(x)-log(log(x))+0.5*log(log(x))/log(x);
        x /= log(1-q); // x=W(x)/ln(1-q)
      }
      Q->param.i[1]=k=floor(1+x); // pour avoir k > x
      //printf("k=%d p=%lf q=%lf\n",k,p,q);
    }
    if((k<1)||(k>=Q->n)||(Q->n<2)) RET_n(0);
    NALLOC2B(int,rep,Q->n,k);
    for(u=0;u<Q->n;u++) // pour tous les sommets u du graphe
      for(t=0;t<k;t++) // pour toutes les lettres
        if(RAND01_r(&Q->rng)<p) rep[u][t]=2; // lettre '*' avec proba p
        else rep[u][t]=(RAND01_r(&Q->rng)<0.5); // sinon lettre 0 ou 1
    Q->data=rep;
    return 0;
  }

  case QUERY_ADJ:{
    int (*rep)[k]=Q->data;
    // est-ce que la distance de Hamming entre rep[i] et rep[j] vaut 1 ?
    int a=0;
    while(k--)
      if(rep[Q->i][k]==1-rep[Q->j][k]){
        a++;
        if(a>1) RET_a(0); // pas adjacent
      }
    RET_a(a>0? 1:0);
  }
  }

  return 1;
}
