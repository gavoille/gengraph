#include "common.h"
#include "../util/misc.h"


int arboricity(query* Q)
/*
  Marche en orienté.

  Utilise Q->rep[i][0..k[ pour la représentation implicite, les k
  pères du sommet i, où k=Q->param.i[1]. Si Q->rep[i][j]<0, c'est que le
  père j de i n'existe pas (i est une racine de la forêt j par
  exemple).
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

  case QUERY_INIT: // calcule Q->n et Q->rep[i][0..k-1]
    SET_n(Q->param.i[0]);
    int const k=Q->param.i[1];
    if(k<1) RET_n(0);       // il faut k>0
    Q->k=k; // pour adjacency_rep()
    ALLOC2(Q->rep,Q->n,k);  // rep=représentation finale
    NALLOCZ(int,P,Q->n,_i); // P=permutation aléatoire
    NALLOC(int,T,Q->n);     // T=arbre aléatoire
    int t,v;

    for(t=0;t<k;){ // pour chaque arbre
      Dyck(T,Q->n-1,1,DYCK_TREE); // calcule un arbre aléatoire T
      T[0]=0; // racine = 0 plutôt que -1, car P[-1] n'existe pas !
      for(v=0;v<Q->n;v++) Q->rep[P[v]][t]=P[T[v]]; // copie et permute le père
      Q->rep[P[0]][t]=-1; // père de la racine = -1
      if(++t<k) Permute(P,Q->n); // si pas fini, on permute aléatoirement P
    }

    free(T);
    free(P);
    return 0;

  }

  return 1;
}


int cactus(query* Q)
/*
  Q->rep[i][0..1] sont les 2 pères du sommet i. L'algorithme est le
  même que pour un outerplanar (soit un k-page avec k=1) sauf qu'un
  sommet u démarrant une nouvelle branche ne peut avoir qu'au plus
  seul voisin z dans la branche précédante. Mais cela ne suffit
  pas. Il faut de plus qu'aucun sommet entre z et T[u] n'ait déjà de
  voisin dans sa branche précédante.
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

  case QUERY_INIT:
    SET_n(Q->param.i[0]);
    int u,z,t;
    Q->k=2; // pour adjacency_rep()
    ALLOC2(Q->rep,Q->n,2);
    NALLOC(int,T,Q->n); // T=arbre DFS aléatoire
    Dyck(T,Q->n-1,1,DYCK_TREE); // calcule un arbre DFS aléatoire T
    for(u=0;u<Q->n;u++) Q->rep[u][0]=T[u],Q->rep[u][1]=-1; // père0 = T[u], père1 = -1 au départ
    for(u=1;u<Q->n;u++){ // parcourt les sommets u de T selon le DFS, sauf la racine
      if(u-T[u]>1){ // ici u démarre une nouvelle branche
        z=u-1; // z=dernier sommet de la branche précédante
        t=0; // t=sommet de la branche vers lequel u va pointer
        while(z!=T[u]){
          if((t==0)&&RANDbit()) t=z; // u veut choisir z
          if((t)&&(Q->rep[z][1]>0)) t=0; // pas bon, z dessous t à déjà un voisin
          z=T[z]; // sommet suivant de la branche
        }
        if(t) Q->rep[u][1]=t; // c'est bon, u peut choisir t
      }
    }
    free(T);
    return 0;
  }

  return 1;
}


int rarytree(query* Q)
/*
  Utilise Q->rep[0] pour le père. Les sommets sont numérotés selon un
  DFS modifié: on pose les fils avant la récursivité (voir Dyck()).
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
    int const n=Q->param.i[0]; if(n<=0) RET_n(0);
    int const z=Q->param.i[2]; if((z!=0)&&(z!=1)) RET_n(0); // z=0 ou 1
    int b=Q->param.i[1]; if(b<2) RET_n(0);
    int *B=Dyck(NULL,n,b-1,DYCK_KTREE); // B=arbre b-aire aléatoire avec n noeuds internes
    SET_n(b*n+1+z);
    Q->k=1; // pour adjacency_rep()
    ALLOC2(Q->rep,Q->n,1); // représentation implicite
    for(b=0;b<Q->n-z;b++) Q->rep[b][0]=B[b]; // copie l'arbre B dans Q->rep, |B|=N-z
    free(B);
    if(z) Q->rep[Q->n-1][0]=0; // le dernier sommet pointe vers la racine 0
    return 0;
  }

  return 1;
}


int ktree(query* Q)
/*
  Q->rep[i][0...k[ sont les k pères du sommet i. Cette fonction
  utilise un 3e paramètre caché, Q->param.i[2] qui vaut 0, 1 ou 2
  suivant s'il faut générer un arbre aléatoire (ktree), un chemin
  (kpath) ou une étoile (kstar).

  FIXME : Cette fonction d'adjacence fait parfois planter le générateur.
  Essayer un certain nombre de fois : ktree 10 5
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

  case QUERY_INIT:; // calcule Q->n et Q->rep[i][0..k[
    int const n=Q->param.i[0], k=Q->param.i[1];
    if((k<0)||(n<=k)) RET_n(0);
    SET_n(n);

    int t,p,w,x,y,*T;
    if(Q->param.i[2]==0) T=Dyck(NULL,Q->n-k-1,1,DYCK_TREE); // arbre de n-k noeuds
    if(Q->param.i[2]==1) ALLOCZ(T,Q->n-k,_i-1); // chemin de n-k noeuds
    if(Q->param.i[2]==2) ALLOC0(T,Q->n-k); // une étoile à n-k noeuds
    Q->k=k; // pour adjacency_rep()
    ALLOC2(Q->rep,Q->n,k); // représentation implicite

    /* Chacun des k+1 sommets de la racine (numéros de 0 à k) ont pour
       pères tous les autres sommets (=> clique) */

    for(t=0;t<=k;t++) // pour les k+1 sommets
      for(p=0;p<k;p++) // pour les k pères 0..k-1
        Q->rep[t][p]=(t+p+1)%(k+1); // il faut sauter t

    /* On utilise le fait que les noeuds de T forment un DFS. En
       traitant les sommets dans l'ordre on est sûr que le père est
       déjà traité */

    for(t=k+1;t<Q->n;t++){ /* on démarre à k+1, les k+1 sommets de la racine sont
                              déjà traités, tout sommet a donc une racine */
      p=T[t-k]; // p=noeud père du sommet t du graphe
      w=randomu(k+1); // indice d'un des sommets du noeud père qui ne sera pas choisi
      p += k; // p=nom réel du père dans le graphe
      Q->rep[t][0]=p; // remplit avec le père lui-même
      x=0; // x=indice des pères pour Q->rep[p], x=0..k-1
      y=(w>0); // y=prochain indice des pères pour Q->rep[t]. Si w=0 on saute le père
      while(x<k){
        Q->rep[t][y++]=Q->rep[p][x++];
        if(w==x) y--;
      }
    }

    free(T);  // libère l'arbre
    return 0;
  }

  return 1;
}
