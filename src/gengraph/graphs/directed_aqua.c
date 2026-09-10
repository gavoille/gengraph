#include "common.h"
#include "../comput/query.h"
#include "../comput/sets.h"


int aqua(query* Q)
/*
  On se sert de rep[i][0..n], n=param[0].
*/
{
  int n=Q->param.i[0]; // n=nombre de paramètres
  int *C=Q->param.i+1; // C=tableau de contraintes
  int k,x,y,t;

  switch(Q->code){

  case QUERY_NAME:{
    int (*rep)[n]=Q->data;
    name_vector(Q->name,rep[Q->i],n,",","",1,"%d");
    return 0;
  }

  case QUERY_INIT:{
    x=*C; // s=Q->param.i[1]=premier terme=la somme
    if(n<=0) RET_n(0);
    int *S=NextPart(NULL,n,x,C);
    Q->n=0; // calcule une fois Q->n pour ALLOC2()
    do Q->n++; while(NextPart(S,n,x,C));
    NALLOC2B(int,rep,Q->n,n); // ici Q->n>0
    Q->n=0; // calcule les sommets
    do{
      for(k=0;k<n;k++) rep[Q->n][k]=S[k];
      Q->n++;
    }while(NextPart(S,n,x,C));
    free(S);
    Q->data=rep;
    return 0;
  }

  case QUERY_ADJ:{
    if(Q->i==Q->j) RET_a(0);
    int (*rep)[n]=Q->data;

    // compte et mémorise les différences entre rep[i] et rep[j]: il y en a au moins 2
    for(k=0,x=y=-1;k<n;k++)
      if(rep[Q->i][k]!=rep[Q->j][k]){
        if((x>=0)&&(y>=0)) RET_a(0); // si plus de 2 différences, alors pas d'arc
        if(x<0) x=k; else if(y<0) y=k;
      }

    // soit on a versé x vers y, soit le contraire
    // k=quantité que l'on peut verser de x à y
    for(t=0;t<2;t++){ // les deux cas sont identiques en inversant x et y
      k=min(C[y],rep[Q->i][x]+rep[Q->i][y]) - rep[Q->i][y];
      if((rep[Q->j][y]==rep[Q->i][y]+k)&&
         (rep[Q->j][x]==rep[Q->i][x]-k)) RET_a(1);
      swap(&x,&y); // inverse x et y
    }
    RET_a(0);
  }
  }

  return 1;
}
