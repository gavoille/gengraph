#include "common.h"
#include "../util/math.h"
#include "../util/query.h"


int debruijn(query* Q)
{
  int const d=Q->param.i[0], b=Q->param.i[1];

  switch(Q->code){

  case QUERY_INIT:{
    if((d<0)||(b<1)) RET_n(0); // il faut d>=0 et b>=1
    Q->n=IntPower(b, d);
    NEW_REP(Q,b,rep);
    for(int i=0;i<Q->n;++i){
      int x=i*b%Q->n;
      for(int j=0;j<b;++j){
        rep[i][j]=x+j;
      }
    }
    return 0;
  }

  case QUERY_NAME:
    name_base(Q->name, Q->i, b, d, ",", "()", 1);
    return 0;
  }

  return graphaux_rep(Q, Q->data);
}


int kautz(query* Q)
/*
  À chaque sommet i, qui est entier de [0,b*(b-1)^(d-1)[, on associe
  un mot (x_1,...,x_d) codé sous la forme d'un entier words[i] de
  [0,b^d[ (d lettres sur un alphabet à b lettres). Alors i et j sont
  adjacents dans le Kautz ssi words[i] et words[j] sont adjacents
  dans le De Bruijn.

  param[] = d b x y où
   x = #sommets du De Buijn = b^d
   y = #sommets du Kautz    = b*(b-1)^(d-1)
*/
{
  int const d=Q->param.i[0],
    b=Q->param.i[1];

  switch(Q->code){

  case QUERY_INIT:{
    if((d<1)||(b<2)) RET_n(0); // il faut d>=1 et b>=2
    Q->n=b;
    int t=b-1, x=Q->n;
    for(int k=1;k<d;k++){
      Q->n *= t;
      x *= b;
    }
    TEST_n(); // fin si n<0
    Q->param.i[2]=x;    // #sommets de De Bruijn
    Q->param.i[3]=Q->n; // #sommets de Kautz
    NALLOC(int,words,Q->n);

    for(int u=0;u<Q->n;u++){ // pour tous les sommets faire ..
      /* On voit un sommet u comme (r,s2...sd) avec r dans [0,b[ et
         s_i de [0,b-1[. On le convertit en (x1,...,xd) avec xd=r et
         x_(d-1)=s2 ou s2+1 suivant si s2<r ou pas, etc. */
      int r=x=u%b;
      int q=u/b;
      for(int k=1;k<d;k++){
        int s=q%t;
        s+=(s>=r);
        r=s;
        q/=t;
        x=x*b+r;
      }
      words[u]=x;
    }
    Q->data=words;
    return 0;
  }

  case QUERY_ADJ:{
    int *words=Q->data;
    int n=Q->param.i[2], // modifie le nb de sommets
       i=words[Q->i],
       j=words[Q->j];

    // issu d'une ancienne version de QUERY_ADJ de debruijn
    int const x=j-(i*b)%n;
    int const y=i-(j*b)%n;
    Q->a=((0<=x)&&(x<b))||((0<=y)&&(y<b))? 1:0;

    Q->n=Q->param.i[3]; // rétablit le nb de sommets
    return 0;
  }
  }

  return 1;
}
