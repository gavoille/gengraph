#include "common.h"
#include "../graph_adjacency.h"


int grid(query* Q)
/*
  Modifie Q->i et Q->j.
*/
{
  int x,y,k,z,p,h,b;
  int const d=Q->param[0];

  switch(Q->code){

  case QUERY_NAME:
    z=1; // z=vrai ssi toutes les dimensions sont < 10
    int R[DIMAX];
    for(k=0;k<d;k++){
      b=Q->param[k+1];
      R[k]=Q->i%b;
      Q->i /= b;
      z &= (b<11);
    }
    name_vector(Q->name,R,d,(z?"":","),(z?"":"()"),0,"%i");
    return 0;

  case QUERY_INIT:
    if(d<0) FatalError(GGERR_INVALID_PARAMETER); // paramètre incorrect
    if(d>DIMAX) FatalError(GGERR_TOO_MANY_PARAMETERS);
    free(Q->wrap); ALLOC(Q->wrap,d);
    for(Q->n=1,k=0;k<d;k++){
      p=Q->param[k+1];
      Q->wrap[k]=(p<0);
      p=abs(p);
      Q->param[k+1]=p;
      Q->n *= p;
    }
    return 0;

  case QUERY_END:
    free(Q->wrap); Q->wrap=NULL;
    return 0;

  case QUERY_ADJ:
    z=h=k=b=0;
    while((k<d)&&(b<2)&&(h<2)){
      p=Q->param[k+1];
      x=Q->i%p;
      y=Q->j%p;
      h=abs(x-y);
      if(h==0) z++;
      if((h>1)&&(Q->wrap[k])&&(((x==0)&&(y==p-1))||((y==0)&&(x==p-1)))) h=1;
      if(h==1) b++;
      Q->i /= p;
      Q->j /= p;
      k++;
    }
    RET_a((b==1)&&(z==(d-1)));
  }

  return 1;
}


int clebsch(query* Q)
{
  if((Q->code==QUERY_ADJ)&&((Q->i|Q->j)==Q->n-1)&&((Q->i&Q->j)==0)) RET_a(1);
  // sommets opposés
  return grid(Q);
}
