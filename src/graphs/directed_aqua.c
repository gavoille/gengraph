#include "common.h"
#include "../graph_adjacency.h"


int aqua(query* Q)
/*
  On se sert de rep[i][0..n], n=param[0].
*/
{
  int n=Q->param[0]; /* n=nombre de paramètres */
  int *C=Q->param+1; /* C=tableau de contraintes */
  int k,x,y,t;

  switch(Q->code){

  case QUERY_END:
    return free_rep(Q);

  case QUERY_NAME:
    name_vector(Q->name,Q->rep[Q->i],n,",","",1,"%i");
    return 0;

  case QUERY_INIT:
    x=*C; /* s=Q->param[1]=premier terme=la somme */
    if(n<0) n=0;
    int *S=NextPart(NULL,n,x,C);
    Q->n=0; /* calcule une fois Q->n pour ALLOC2() */
    do Q->n++; while(NextPart(S,n,x,C));
    ALLOC2(Q->rep,Q->n,n); /* ici Q->n>0 */
    Q->n=0; /* calcule les sommets */
    do{
      for(k=0;k<n;k++) Q->rep[Q->n][k]=S[k];
      Q->n++;
    }while(NextPart(S,n,x,C));
    free(S);
    return 0;

  case QUERY_ADJ:
    if(Q->i==Q->j) RET_a(0);

    /* compte et mémorise les différences entre rep[i] et rep[j]: il y en a au moins 2 */
    for(k=0,x=y=-1;k<n;k++)
      if(Q->rep[Q->i][k]!=Q->rep[Q->j][k]){
        if((x>=0)&&(y>=0)) RET_a(0); /* si plus de 2 différences, alors pas d'arc */
        if(x<0) x=k; else if(y<0) y=k;
      }

    /* soit on a versé x vers y, soit le contraire */
    /* k=quantité que l'on peut verser de x à y */
    for(t=0;t<2;t++){ // les deux cas sont identiques en inversant x et y
      k=min(C[y],Q->rep[Q->i][x]+Q->rep[Q->i][y]) - Q->rep[Q->i][y];
      if((Q->rep[Q->j][y]==Q->rep[Q->i][y]+k)&&
         (Q->rep[Q->j][x]==Q->rep[Q->i][x]-k)) RET_a(1);
      SWAP(x,y); // inverse x et y
    }
    RET_a(0);
  }

  return 1;
}
