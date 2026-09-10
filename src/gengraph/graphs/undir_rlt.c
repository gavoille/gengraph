#include "common.h"
#include "../comput/misc.h"
#include "../comput/math.h"
#include "../xy.h"


int rlt(query* Q)
/*
  Utilise stored().

  Pour simplifier, on prend V = [0,2p[ x [0,2q[ comme ensemble de
  points de la grille, c'est-à-dire les couples (i,j) avec i et j
  pairs. On en déduit que l'ensemble M des points milieu est [0,2p-1[
  x [0,2q-1[ \ V, c'est-à-dire des points qui ont au moins une
  coordonnées impaires.

  Pour chaque point milieu R, il faut prendre tous les points A
  possibles de la grille et vérifier que le point B symétrique de A
  selon R est dans la grille, que l'arête résultante (le segment [AB])
  soit de la bonne longueur (<=d) et n'intersectent aucune autre arête
  déjà en place dans E.
*/
{
  switch(Q->code){

  case QUERY_INIT:{
    int const p=Q->param.i[0], q=Q->param.i[1];
    if((p<=0)||(q<=0)) RET_n(0);
    Q->n=p*q;

    int d=Q->param.i[2];
    if(d<0) d=2*Q->n; // d=+∞
    if(d!=0) d=2*d-1; // d=1->1, d=2->3, d=3->5, etc.

    int const m=(2*p-1)*(2*q-1)-p*q; // m=nombre d'arêtes=nombre de points dans M
    int const mod2=(~1); // mask (avec &) pour entier pair inférieur

    // max(t1,t2)=nombre de points maximum que l'on peut mettre dans L
    int t1=(p&1); t1=(p==1)? 1 : p*(q-t1)/2+t1;
    int t2=(q&1); t2=(q==1)? 1 : q*(p-t2)/2+t2;

    NALLOC(int,M,2*m); // M=liste de points milieu de chaque arête
    NALLOC(int,E,4*m); // E=liste des segments [AB] qui sont des arêtes
    NALLOC(int,L,2*max(t1,t2)); // L=liste des points A possibles pour un point R de M
    Q->G=new_graph(Q->n);
    DegreesZero(Q->G);

    int i,j,k,t,u,v;
    int Ri,Rj,i0,i1,j0,j1,di,dj;
    point A,B,E0,E1;
    int nM=0;
    int nE=0;
    int nL;

    // initialise les points de M
    if(d) // si d=0, il faut nM=0
      for(i=0;i<2*p-1;++i)
        for(j=0;j<2*q-1;j++)
          if((i&1)||(j&1)) M[nM++]=i,M[nM++]=j; // au moins une coord. impaire

    while(nM){ // tant que M n'est pas vide (et d<>0)
      t=randomu_r(&Q->rng,nM)&mod2; // position (paire) aléatoire
      Ri=M[t],Rj=M[t+1]; // R=(Ri,Rj) points aléatoire de M
      M[t+1]=M[--nM],M[t]=M[--nM]; // supprime R de M

      // détermine la liste L des points A=(i,j) possibles pour R. Il
      // faut R milieu de [AB] donc B=2R-A, A et B dans [0,2p-1[ x
      // [0,2q-1[, et aussi que ]AB[ ne soit pas trop grand et ne
      // contienne aucun point entier à part R. Pour cela, il suffit
      // que les coordonnées de (R-A) soient premières entre elles. A
      // cause des symétries, seuls certains points A doivent être
      // testés dans le rectangle [i0,i1]x[j0,j1] comme suit:
      if(Rj<q) j0=0,j1=Rj&mod2; else j0=(Rj+1)&mod2,j1=2*q-2;
      if(Ri<p) i0=0,i1=2*Ri; else i0=2*Ri-2*p+2,i1=2*p-2;

      nL=0;
      for(i=i0;i<=i1;i+=2){
        A.y=i;B.y=2*Ri-i;di=abs(i-Ri);
        for(j=j0;j<=j1;j+=2){
          dj=abs(j-Rj);
          if((j==Rj)&&(i>Ri)) continue; // AR même colonne et A au-dessus
          if((j==Rj)&&(di>1)) continue; // AR même colonne et A,R pas voisins
          if((i==Ri)&&(dj>1)) continue; // AR même ligne et A,R pas voisins
          if(max(di,dj)>d) continue; // [AR] est trop long
          if(gcd(di,dj)!=1) continue; // ]AR[ contient un point entier
          A.x=j;B.x=2*Rj-j;
          // est-ce que ]AB[ intersecte une arête de E ?
          for(k=0;k<nE;k+=4){ // pour toutes les arêtes e=(E0,E1) de E
            E0.y=E[k+0],E0.x=E[k+1];
            E1.y=E[k+2],E1.x=E[k+3];
            if(SegmentsInters(A,B,E0,E1)) break; // si intersection
          }
          if(k<nE) continue; // A n'est pas bon: suivant
          L[nL++]=i,L[nL++]=j; // ajoute A=(i,j) à L
        }
      }

      // choisit un point A de L, met à jour le degré des sommets A et
      // B, et met l'arête correspondante dans E
      t=randomu_r(&Q->rng,nL)&mod2; // position (paire) aléatoire
      u=(   L[t]/2)*q + (   L[t+1]/2); // u=numéro du sommet de A
      v=(Ri-L[t]/2)*q + (Rj-L[t+1]/2); // v=numéro du sommet de B
      Q->G->d[u]++;
      Q->G->d[v]++;
      E[nE++]=L[t],E[nE++]=L[t+1]; // A
      E[nE++]=2*Ri-L[t],E[nE++]=2*Rj-L[t+1]; // B
    }

    // copie les arêtes de E dans Q->G
    for(u=0;u<Q->G->n;u++) ALLOC(Q->G->L[u],Q->G->d[u]); // alloue les listes
    DegreesZero(Q->G); // pour AddEdge()
    for(k=0;k<nE;k+=4){
      u=(E[k+0]/2)*q + (E[k+1]/2); // u=numéro du sommet de A
      v=(E[k+2]/2)*q + (E[k+3]/2); // v=numéro du sommet de B
      AddEdge(Q->G,u,v); // ajoute l'arête u-v
    }

    // fin
    free(M);
    free(E);
    free(L);
    break;
  }
  }
  
  return stored(Q);
}
