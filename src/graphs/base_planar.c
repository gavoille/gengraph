#include "common.h"
#include "../graph_adjacency.h"


int planar(query* Q)
/*
  Q->rep[u][0..1] = représentation implicite de u, ses au plus deux
  pères.
*/
{
  switch(Q->code){

  case QUERY_END:
    free_graph(Q->G); Q->G=NULL;
    return free_rep(Q);

  case QUERY_ADJ:
    return adjacency_rep(Q);

  case QUERY_GRAPH:
    return graph_rep(Q);

  case QUERY_INIT:;
    int n=Q->param[0]; // n=nombre de faces
    int f=Q->param[1]; // f=taille maximum des faces internes
    int d=Q->param[2]; // d=degré des sommets internes
    int const w=(f<0); // w=vrai ssi face de taille au plus |f|

    f=abs(f);
    if((f<3)||(n<=0)) RET_n(0);

    /* Le nombre maximum de sommets du graphe est a priori
       f+(n-1)*(f-2) = n(f-2)+2: 1 cycle de taille f au départ et on
       crée, pour chaque autre face, au plus f-2 nouveaux sommets */

    int k=n*(f-2)+2;     // k=nombre max de sommets
    if(d<0) d=k;         // pas de contraintes de degré
    NALLOCZ(int,A,k,-1); // A[u]=1er voisin de u, aucun par défaut
    NALLOCZ(int,B,k,-1); // B[u]=2e voisin de u, aucun par défaut
    NALLOC(int,C,k);     // C[i]=u=i-ème sommet u de la face extérieure
    NALLOC(int,T,k);     // pour mettre à jour C
    NALLOCZ(int,D,k,2);  // D[u]=degré du sommet u, 2 par défaut

    /* initialisation de la 1ère face = 1ère face extérieure */
    int fr=(w)? 3+randomu(f-2) : f; // fr=taille de la 1ère face
    for(Q->n=0;Q->n<fr;Q->n++){
      A[Q->n]=(Q->n+1)%fr; // père vers le prochain du cycle
      C[Q->n]=Q->n; // face extérieure
    }
    int c=Q->n; // c=|C|=nombre de sommets de la face extérieure */
    int a,b,t,s,p,u;

    /* ajoute les n-1 autres faces */
    /* ici Q->n est le nouveau sommet courant */

    while((--n)>0){ // tant qu'il reste une face à faire
      fr=(w)? 3+randomu(f-2) : f; // fr=taille de la nouvelle face
      k=randomu(c); // C[k]=un sommet de C au hasard
      A[Q->n]=C[k]; // 1er père de C[k]
      D[C[k]]++; // un voisin de plus pour C[k]

      /* on va tester les voisins valides (degré interne >= d) autour
         de C[k], puis en choisir un au hasard. Enfin on le connectera
         par un chemin jusqu'au nouveau sommet courant, Q->n, et on
         mettra à jour la face extérieure. */

      p=min(fr-2,c/2); // p=nombre maximum de sommets de part et
                        // d'autre de C[k] dont il faut tester le degré

      /* teste les successeurs de C[k] sur C: C[k+1]...C[k+p] */
      for(a=1;a<=p;a++) if(D[C[(k+a)%c]]<d) break;
      if(a>p) a--;
      // ici on peut se connecter à n'importe quel sommet entre C[k+1]..C[k+a]

      /* teste les prédécesseurs de C[k] sur C: C[k-1]...C[k-p] */
      for(b=1;b<=p;b++) if(D[C[(k-b+c)%c]]<d) break;
      if(b>p) b--;
      // ici on peut se connecter à n'importe quel sommet entre C[k-1]..C[k-b]

      t=randomu(a+b); // choisit 1 indice parmi [0,a+b[
      if(t<a) s=1; else{ s=-1; t-=a; }
      p=fr-t-3; // p=nombre de sommets du chemin, Q->n non compris, p=0 possible

      // t random dans [0,a[ si s>0
      // t random dans [0,b[ si s<0
      // s>0 => chemin = C[k]-N-(N+1)- ... - (N+p)-C[k+t+1]
      // s<0 => chemin = C[k-t-1]-(N+p)- ... - (N+1)-N-C[k]

      b=(k+s*(t+1)+c)%c; // C[b]=C[k+t+1] ou C[k-t-1]=sommet à connecter
      D[C[b]]++; // un voisin de plus pour C[b]
      for(u=Q->n;u<Q->n+p;u++) B[u]=u+1; // adjacence du chemin
      B[u]=C[b]; // le dernier sommet du chemin pointe sur C[b], u=Q->n possible

      /* mise à jour de C: on supprime d'abord les sommets de C qui
         vont passer à l'intérieur, puis on calcule dans T la nouvelle
         face extérieur (en sautant les sommets effacés de C):
         - si s>0, il faut supprimer C[k+1]...C[k+t]
         - si s<0, il faut supprimer C[k-t]...C[k-1]
      */
      for(u=1,k+=c;u<=t;u++) C[(k+u*s)%c]=-1; // supprime des sommets de C

      /* créer la nouvelle face extérieure T, a=|T| */
      for(u=a=0;u<=p;u++) T[a++]=Q->n++; // commence par les p+1 nouveaux sommets
      for(u=0,b+=c;u<c;u++) // le reste de l'ancienne face extérieure
        if(C[(b+u*s)%c]>=0) T[a++]=C[(b+u*s)%c];

      SWAP(C,T); // échange C et T
      c=a; // nouvelle taille de C
    }

    free(T);
    free(C);
    free(D);

    /* recopie A,B dans Q->rep */
    Q->k=2; // pour adjacency_rep()
    ALLOC2(Q->rep,Q->n,2);
    for(u=0;u<Q->n;u++){
      Q->rep[u][0]=A[u];
      Q->rep[u][1]=B[u];
    }
    free(A);
    free(B);
    return 0;
  }

  return 1;
}
