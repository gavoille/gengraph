#include "common.h"
#include "../comput/query.h"
#include "../comput/sets.h"


int linial(query* Q)
/*
  rep[i][0..t[ = représentation du nom du sommet i = sa vue.
*/
{
  int const m=Q->param.i[0], t=Q->param.i[1];
  int k,u;

  switch(Q->code){

  case QUERY_NAME:{
    int (*rep)[t]=Q->data;
    if(m<10) name_vector(Q->name,rep[Q->i],t,"","",1,"%d");
    else name_vector(Q->name,rep[Q->i],t,",","()",1,"%d");
    return 0;
  }

  case QUERY_INIT:{
    if((m<t)||(t<1)||(m<2)) RET_n(0); // il faut m>=t>=1 et m>=2
    for(Q->n=1,k=m-t+1;k<=m;k++) Q->n *= k; // calcul Q->n
    NALLOC2B(int,rep,Q->n,t);
    NALLOC(int,S,t);
    NALLOC(int,P,t);
    NextArrangement(S,P,-1,t); // initialisation de S et P
    for(u=0;u<Q->n;u++){ // génère tous les arrangements
      for(k=0;k<t;k++) rep[u][k]=S[P[k]];
      NextArrangement(S,P,m,t);
    }
    free(P);
    free(S);
    Q->data=rep;
    return 0;
  }

  case QUERY_ADJ:{
    int (*rep)[t]=Q->data;
    if((rep[Q->i][0]!=rep[Q->j][t-1])||(m==t)){
      for(u=1,k=0;u<t;u++,k++) if(rep[Q->i][u]!=rep[Q->j][k]) break;
      if(u==t) RET_a(1);
    }
    if(Q->i<Q->j){ swap(&Q->i,&Q->j); return linial(Q); }
    RET_a(0);
  }
  }

  return 1;
}


int linialc(query* Q)
/*
  Comme Linial ou presque.
*/
{
  if(Q->code==QUERY_INIT){
    int const m=Q->param.i[0],
      t=Q->param.i[1],
      m1=m-1;
    if((m<t)||(t<0)||(m<2)) RET_n(0); // il faut m>=t>=0 et m>=2
    int u,k,v,x,y;
    for(Q->n=m,k=1;k<t;k++) Q->n *= m1; // calcule Q->n=m*(m-1)^t
    NALLOC2B(int,rep,Q->n,t);
    // on transforme u en (x0,x1,...x_t) avec x0 in [0,m[ et x_i in [0,m-1[
    for(u=0;u<Q->n;u++){
      x=rep[u][0]=(u%m);
      for(v=u/m,k=1;k<t;k++){
        y = v%m1; // y in [0,m-1[
        v /= m1;
        x=rep[u][k]=y+(y>=x); // si x=y, on incrémente y
      }
    }
    Q->data=rep;
    return 0;
  }

  return linial(Q);
}
