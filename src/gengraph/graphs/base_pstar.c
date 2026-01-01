#include "common.h"
#include "../util/query.h"
#include "../util/sets.h"


int gpstar(query* Q)
/*
  rep[i][0...n[ = représentation de la permutation du sommet i.
*/
{
  int const n=Q->param.i[0];
  int k,u;

  switch(Q->code){

  case QUERY_NAME:{
    int (*rep)[n]=Q->data;
    if(n<10) name_vector(Q->name,rep[Q->i],n,"","",1,"%d");
    else name_vector(Q->name,rep[Q->i],n,",","()",1,"%d");
    return 0;
  }

  case QUERY_INIT:{
    if(n<=0) RET_n(0);
    for(Q->n=1,k=2;k<=n;k++) Q->n *= k;
    NALLOC2B(int,rep,Q->n,n); // ici Q->n>0
    NALLOCZ(int,P,n,_i); // initialise P
    // génère toutes les permutations
    for(u=0;u<Q->n;u++){
      for(k=0;k<n;k++) rep[u][k]=P[k]+1; // copie P dans rep
      NextPermutation(P,n,NULL);
    }
    free(P);
    Q->data=rep;
    return 0;
  }

  case QUERY_ADJ:{
    int (*rep)[n]=Q->data;
    /* distance de Hamming: on compte les différences entre les
       tableaux rep[i] et rep[j] */
    for(k=u=0;k<n;k++) u += (rep[Q->i][k]!=rep[Q->j][k]);
    RET_a(u==Q->param.i[1]? 1:0);
  }
  }

  return 1;
}


int pstar(query* Q)
/*
  rep[i][0...n[ = représentation de la permutation du sommet i.
  Presque comme gpstar() avec Q->param.i[1]=2.
*/
{
  if(Q->code==QUERY_ADJ){
    int const n=Q->param.i[0];
    int (*rep)[n]=Q->data;
    // il faut deux différences dont le premier chiffre
    Q->a=(rep[Q->i][0]!=rep[Q->j][0])? 1:0;
    if(Q->a==0) return 0; // sinon comme gpstar() avec Q->param.i[1]=2
  }

  return gpstar(Q);
}


int pancake(query* Q)
/*
  Utilise i<>j.
  rep[i][0...n[ = représentation de la permutation du sommet i.
  On utilise Q->param.i[1] pour le signe de la permutation:
   s=+1 pour pancake()
   s=-1 pour bpancake()
*/
{
  int const n=Q->param.i[0];
  int (*rep)[n]=Q->data;

  switch(Q->code){

  case QUERY_NAME:
    name_vector(Q->name,rep[Q->i],Q->param.i[0]," ","",1,(Q->param.i[1]<0)?"%+d":"%d");
    return 0;

  case QUERY_INIT:
    gpstar(Q); // génère les n! permutations
    Q->param.i[1]=1; // signe>0
    return 0;

  case QUERY_ADJ:{
    // test d'adjacence à partir de rep[i] et rep[j]
    if(Q->i==Q->j) RET_a(0); // il est important d'avoir i<>j
    int const s=Q->param.i[1]; // signe pour le reversal
    int k=Q->param.i[0],z=0;
    do k--; while(rep[Q->i][k]==rep[Q->j][k]); // i<>j, donc on s'arrête toujours
    while((k>=0)&&(rep[Q->i][k]==s*rep[Q->j][z])) k--,z++; // teste le "reversal" signé
    RET_a((k<0)? 1:0); // adjacent si préfixe=reversal
  }
  }

  return 1;
}


int bpancake(query* Q)
/*
  rep[i][0...n[ = représentation de la permutation signée du sommet
  i. Il s'agit de n valeurs différentes (en valeur absolue) de
  {1,2,...,n,-1,-2,...,-n}. On évite soigneusement 0, car -0=+0.
*/
{
  if(Q->code==QUERY_INIT){
    Q->param.i[1]=-1; // signe<0
    int const n=Q->param.i[0];
    int k,p,q,t,c,u;
    if(n<=0) RET_n(0);
    for(t=1,k=2;k<=n;k++) t *= k; // calcule t=n!
    p=(1<<n); // p=2^n
    SET_n(p*t); // Q->n=#sommets, forcément >0
    NALLOC2B(int,rep,Q->n,n); // permutations signées représentant les sommets
    NALLOCZ(int,P,n,_i); // initialise une permutation P (non signée)

    /* Génère toutes les permutations signées. On représente les
       signes par les bits de l'entier q=0...2^n-1. Si bit à 1 -> +1,
       sinon -> -1 */

    for(c=u=0;c<t;c++){ // répète n! fois
      for(q=0;q<p;q++,u++) // répète 2^n fois
        for(k=0;k<n;k++){ // (1<<k)=mask=bit-0,bit-1,bit-2...,bit-(n-1)
          rep[u][k]=P[k]+1; // copie P dans rep avec le signe +/-1
          if(q&(1<<k)) rep[u][k] *= -1; // copie P dans rep avec le signe +/-1
        }
      NextPermutation(P,n,NULL);
    }

    free(P);
    Q->data=rep;
    return 0;
  }

  return pancake(Q);
}
