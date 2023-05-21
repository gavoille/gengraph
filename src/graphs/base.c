#include "graphs.h"
#include "../graph_adjacency.h"


int prime(query* Q)
{
  switch(Q->code){
  case QUERY_INIT: RET_n(Q->param[0]);
  case QUERY_ADJ: RET_a( (Q->i>0)&&(Q->j>1)&&((Q->i%Q->j)==0) );
  }
  return 1;
}


int paley(query* Q)
/*
  Le résidu est r=|i-j|. Pour savoir si r est un carré, on teste s'il
  existe un entier k<=(n-1)/2 tel que (k*k)%n=r. Le nombre de carrés
  si dans Z/nZ, si n est premier vaut (n+1)/2.
*/
{
  int const n=Q->param[0];
  switch(Q->code){
  case QUERY_INIT: RET_n(n);
  case QUERY_ADJ:;
    int const q=n/2;
    int const r=abs(Q->i-Q->j);
    for(int k=1;k<=q;k++) if(r==((k*k)%n)) RET_a(1);
    RET_a(0);
  }
  return 1;
}


int comb(query* Q)
/*
  Utilise i<j.
  On pourrait utiliser "grid 1 n -star -1".
*/
{
  int const n=Q->param[0];
  switch(Q->code){
  case QUERY_INIT: RET_n(2*n);
  case QUERY_ADJ: RET_a( ((Q->j<n)&&(Q->j==Q->i+1))||(Q->j==Q->i+n) );
  }
  return 1;
}


int sunlet(query* Q)
/*
  Utilise i<j.
  On pourrait utiliser: "grid 1 -n -apex -1"
*/
{
  if((Q->code==QUERY_ADJ)&&(Q->i==0)&&(Q->j==Q->param[0]-1)) RET_a(1);
  return comb(Q);
}


int mycielski(query* Q)
/*
  Utilise i<j.
  Modifie Q->i et Q->j.
*/
{
  int ki,kj,b,k,t;
  switch(Q->code){

  case QUERY_INIT:
    k=Q->param[0];
    RET_n((k<2)? 0 : 3*(1<<(k-2))-1);

  case QUERY_ADJ:
    ki=ceil(log2((double)(Q->i+2)/3.));
    kj=ceil(log2((double)(Q->j+2)/3.));
    k=3*(1<<kj)-2; /* rem: k est pair */
    b=(Q->j==k);
    if(ki==kj) RET_a(b);
    if(b) RET_a(0);
    t=Q->j-(k/2);
    if(t==Q->i) RET_a(0);
    if(Q->i<t){ Q->j=t; return mycielski(Q); }
    Q->j=Q->i;Q->i=t;
    return mycielski(Q);

  }
  return 1;
}


int windmill(query* Q)
{
  switch(Q->code){
  case QUERY_INIT: RET_n(2*Q->param[0]+1);
  case QUERY_ADJ: RET_a((Q->i==0)||((Q->i&1)&&(Q->j==Q->i+1)));
  }
  return 1;
}


int matching(query* Q)
/*
  Utilise i<j, et marche en orienté.
  On pourrait utiliser aussi: "fdrg 2n 1 ."
*/
{
  switch(Q->code){
  case QUERY_INIT: RET_n(2*Q->param[0]);
  case QUERY_ADJ: RET_a((Q->i==Q->j-1)&&(Q->j&1));
  }
  return 1;
}


int ring(query* Q)
/*
  Marche en orienté.
  Q->param[0]=k+1
  Q->param[1]=n
  Q->param[2..k+2]=cordes c_i>=-n
*/
{
  int const t=Q->param[0]+1;
  int const n=Q->param[1];
  int u;

  switch(Q->code){

  case QUERY_INIT:
    for(u=2;u<t;u++) if(Q->param[u]<-n) FatalError(6); // paramètre incorrect
    RET_n(n);

  case QUERY_ADJ:;
    int const b=!(Q->directed);
    for(u=2;u<t;u++){
      if(Q->j==((Q->i+Q->param[u]+n)%n)) RET_a(1);
      if(b && (Q->i==((Q->j+Q->param[u]+n)%n))) RET_a(1);
    }
    RET_a(0);
  }

  return 1;
}


int cage(query* Q)
/*
  Marche en orienté.
  Q->param[0]=k+1
  Q->param[1]=n
  Q->param[2..k+2]=cordes c_i>=-n
*/
{
  int const k=Q->param[0]-1;
  int const n=Q->param[1];

  switch(Q->code){

  case QUERY_INIT:
    if(k<1) FatalError(6); // paramètre incorrect
    for(int i=0;i<k;i++) if(Q->param[i+2]<-n) FatalError(6); // paramètre incorrect
    RET_n(n);

  case QUERY_ADJ:
    if(Q->j==(Q->i+1)%n) RET_a(1); // cycle
    if(Q->j==(Q->i+Q->param[(Q->i%k)+2]+n)%n) RET_a(1); // corde
    if(Q->directed) RET_a(0);
    if(Q->i==(Q->j+1)%n) RET_a(1);
    if(Q->i==(Q->j+Q->param[(Q->j%k)+2]+n)%n) RET_a(1);
    RET_a(0);
  }

  return 1;
}


int crown(query* Q)
/*
  Utilise i<j.
*/
{
  int k=Q->param[0];
  switch(Q->code){
  case QUERY_INIT: RET_n(2*k);
  case QUERY_ADJ: RET_a((Q->i<k)&&(Q->j>=k)&&(Q->i!=(Q->j-k)));
  }
  return 1;
}


int fan(query* Q)
/*
  Utilise i<j.
  On pourrait utiliser aussi: "grid 1 p -apex q"
*/
{
  int const p=Q->param[0];
  int const q=Q->param[1];
  switch(Q->code){
  case QUERY_INIT: RET_n(p+q);
  case QUERY_ADJ: RET_a(((Q->j==Q->i+1)&&(Q->j<p))||((Q->i<p)&&(Q->j>=p)));
  }
  return 1;
}


int split(query* Q)
/*
  Utilise i<j.
  On pourrait utiliser aussi: "ring p . -not -apex q"
*/
{
  switch(Q->code){
  case QUERY_INIT: RET_n(Q->param[0]);
  case QUERY_ADJ: RET_a((Q->i<Q->param[1])||(Q->j<Q->param[1]));
  }
  return 1;
}


int chess(query* Q)
{
  int const p=Q->param[0];
  int const q=Q->param[1];

  switch(Q->code){

  case QUERY_NAME:
    name_base(Q->name,Q->i,Q->param[0],2,",","()",1);
    return 0;

  case QUERY_INIT: RET_n(p*q);

  case QUERY_ADJ:;
    int const x=Q->param[2];
    int const y=Q->param[3];
    int const xi=Q->i%p;
    int const yi=Q->i/p;
    int const xj=Q->j%p;
    int const yj=Q->j/p;
    RET_a(((abs(xi-xj)==x)&&(abs(yi-yj)==y))||((abs(xi-xj)==y)&&(abs(yi-yj)==x)));
  }

  return 1;
}


int klein(query* Q)
/*
  Positionne les points selon une grille p x q.
*/
{
  int const p=abs(Q->param[0]);
  int const q=abs(Q->param[1]);

  switch(Q->code){

  case QUERY_END:
    return free_pos(Q);

  case QUERY_INIT:
    if((p<1)||(q<1)) FatalError(6);
    SET_n(p*q);
    ALLOCZ(Q->xpos,Q->n,_i%q); // fixe les coordonnées X
    ALLOCZ(Q->ypos,Q->n,_i/q); // fixe les coordonnées Y
    SETT.XYtype=XY_USER; // coordonnées fixées par l'utilisateur
    return InitXY(Q); // pour les options -xy noise/scale ...

  case QUERY_NAME:;
    int R[]={ Q->i%q, Q->i/q };
    name_vector(Q->name,R,2,",","()",0,"%i");
    return 0;

  case QUERY_ADJ:;
    int const xi=Q->i%q;
    int const yi=Q->i/q;
    int const xj=Q->j%q;
    int const yj=Q->j/q;
    // adjacence grille
    if((xi==xj)&&(abs(yi-yj)==1)) RET_a(1);
    if((yi==yj)&&(abs(xi-xj)==1)) RET_a(1);
    // wrap ou twist
    int const p1=p-1;
    int const q1=q-1;
    int const t0=Q->param[0]<0; // Q->param[0] twist ?
    int const t1=Q->param[1]<0; // Q->param[1] twist ?
    if( (((xi==0)&&(xj==q1))||((xi==q1)&&(xj==0)))&&
        ((t0&&(yi+yj==p1))||((!t0)&&(yi==yj))) ) RET_a(1);
    if( (((yi==0)&&(yj==p1))||((yi==p1)&&(yj==0)))&&
        ((t1&&(xi+xj==q1))||((!t1)&&(xi==xj))) ) RET_a(1);
    RET_a(0);
  }

  return 1;
}


int clebsch(query* Q)
{
  if((Q->code==QUERY_ADJ)&&((Q->i|Q->j)==Q->n-1)&&((Q->i&Q->j)==0)) RET_a(1);
  /* sommets opposés */
  return grid(Q);
}


int rplg(query* Q)
/*
  Q->param[0]=n
  Q->dparam[0]=t
  Q->dparam[1]=∑_i w_i
  Q->drep[i][0]=degré moyen du sommet i = (n/(i+1))^(1/(t-1))
*/
{
  switch(Q->code){

  case QUERY_END:
    free(Q->drep);
    return 0;

  case QUERY_ADJ:
    RET_a( (RAND01 < (Q->drep[Q->i][0]*Q->drep[Q->j][0]/Q->dparam[1])) );

  case QUERY_INIT:
    SET_n(Q->param[0]);
    int const t=Q->dparam[0];
    if(t<=1) FatalError(6); // paramètre incorrect
    double const n=Q->n;
    double const c=1.0/(t-1.0);
    double s=0;

    ALLOC2(Q->drep,Q->n,1);
    for(int k=0;k<Q->n;k++) s += (Q->drep[k][0]=pow(n/((double)k+1.0),c));
    Q->dparam[1]=s;

    return 0;
  }

  return 1;
}


int butterfly(query* Q)
/*
  Modifie Q->i et Q->j.
*/
{
  int d=Q->param[0]+1; /* d=dim+1 */
  switch(Q->code){

  case QUERY_INIT:
    d--;         /* d=dim */
    Q->n=(1<<d); /* n=2^dim */
    Q->n *= d+1; /* n=(dim+1)*2^dim */
    return 0;

  case QUERY_ADJ:;
    int x=Q->i/d;Q->i%=d; /* i -> (x,i) = (mot binaire,niveau) */
    int y=Q->j/d;Q->j%=d; /* j -> (y,j) = (mot binaire,niveau) */

    if(Q->j==Q->i+1) RET_a((x==y)||((x^y)==(1<<Q->i)));
    if(Q->i==Q->j+1) RET_a((x==y)||((x^y)==(1<<Q->j)));
    RET_a(0);
  }

  return 1;
}


int debruijn(query* Q)
{
  int const d=Q->param[0], b=Q->param[1];
  int k;

  switch(Q->code){

  case QUERY_INIT:
    if((d<0)||(b<1)) RET_n(0); // il faut d>=0 et b>=1
    for(Q->n=1,k=0;k<d;k++) Q->n *= b;
    return 0;

  case QUERY_ADJ:;
    int const x=Q->j-(Q->i*b)%Q->n;
    int const y=Q->i-(Q->j*b)%Q->n;
    RET_a(((0<=x)&&(x<b))||((0<=y)&&(y<b)));
  }

  return 1;
}


int barbell(query* Q)
/*
  Utilise i<j.
*/
{
  int const n1=abs(Q->param[0]), n2=abs(Q->param[1]), p=Q->param[2];
  switch(Q->code){

  case QUERY_INIT:
    RET_n(n1+n2+p-1);

  case QUERY_ADJ:
    if(Q->j<n1){
      if(Q->param[0]<0) RET_a((Q->j==Q->i+1)||((Q->i==0)&&(Q->j==n1-1))); /* cycle 1 */
      RET_a(1); /* clique 1 */
    }
    if(Q->i>=n1-1+p){
      if(Q->param[1]<0) RET_a((Q->j==Q->i+1)||((Q->i==n1-1+p)&&(Q->j==n1+n2+p-2))); /* cycle 2 */
      RET_a(1); /* clique 2 */
    }
    if((n1-1<=Q->i)&&(Q->j<n1+p)) RET_a((Q->j-Q->i==1)); /* chemin */
    RET_a(0);
  }

  return 1;
}


int shuffle(query* Q)
{
  int n=Q->param[0];
  switch(Q->code){

  case QUERY_NAME:
    name_base(Q->name,Q->i,2,n,"","",0);
    return 0;

  case QUERY_INIT:
    RET_n(1<<n);

  case QUERY_ADJ:
    if((Q->i>>1)==(Q->j>>1)) RET_a(1);
    n=Q->n/2;
    if(Q->j==((Q->i<<1)%Q->n+(Q->i>=n))) RET_a(1);
    if(Q->j==((Q->i>>1)+((Q->i&1)?n:0))) RET_a(1);
    RET_a(0);
  }

  return 1;
}
