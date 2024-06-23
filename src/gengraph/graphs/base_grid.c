#include "common.h"


int grid(query* Q)
/*
  Modifie Q->i et Q->j.
*/
{
  int const d=Q->param.i[0];

  switch(Q->code){

  case QUERY_NAME: {
    bool z = true; // z=vrai ssi toutes les dimensions sont < 10
    int R[DIMAX], i = Q->i;
    for (int k = 0; k < d; ++k) {
      int b = Q->param.i[k + 1];
      R[k] = i % b;
      i /= b;
      z = z && b < 11;
    }
    name_vector(Q->name, R, d, z ? "" : ",", z ? "" : "()", 0, "%d");
    return 0;
  }

  case QUERY_INIT:{
    if(d<0) FatalError(GGERR_INVALID_PARAMETER); // paramètre incorrect
    if(d>DIMAX) FatalError(GGERR_TOO_MANY_PARAMETERS, Q->gType, Q->gName);
    NALLOC(int,wrap,d);
    Q->n=1;
    for(int k=0;k<d;k++){
      int p=Q->param.i[k+1];
      wrap[k]=(p<0);
      p=abs(p);
      Q->param.i[k+1]=p;
      Q->n *= p;
    }
    Q->data=wrap;
    return 0;
  }

  case QUERY_ADJ:{
    int *wrap=Q->data;
    int z,h,k,b;
    z=h=k=b=0;
    while((k<d)&&(b<2)&&(h<2)){
      int p=Q->param.i[k+1];
      int x=Q->i%p, y=Q->j%p;
      int h=abs(x-y);
      if(h==0) z++;
      if((h>1)&&(wrap[k])&&(((x==0)&&(y==p-1))||((y==0)&&(x==p-1)))) h=1;
      if(h==1) b++;
      Q->i /= p;
      Q->j /= p;
      k++;
    }
    RET_a((b==1)&&(z==(d-1)));
  }

  case QUERY_GRAPH: {
    int * wrap = Q->data;
    struct rep_optim * optim = new_rep(Q->n, d);
    REP_MATRIX(optim, rep);
    int i = 0;
    for (i = 0; i < Q->n; ++i) {
      int jmp = 1;
      for (int k = 0; k < d; ++k) {
        int mul = jmp * Q->param.i[k + 1];
        if (i % mul < jmp) {
          rep[i][k] = wrap[k] ? i + mul - jmp : -1;
        } else {
          rep[i][k] = i - jmp;
        }
        jmp = mul;
      }
    }
    graphaux_rep(Q, optim);
    free(optim);
    return 0;
  }
  }

  return 1;
}


int clebsch(query* Q)
{
  if((Q->code==QUERY_ADJ)&&((Q->i|Q->j)==Q->n-1)&&((Q->i&Q->j)==0)) RET_a(true);
  // sommets opposés
  return grid(Q);
}
