#include "common.h"
#include "../util/misc.h"


int arboricity(query* Q)
/*
  Marche en orienté.

  Utilise rep[i][0..k[ pour la représentation implicite, les k
  pères du sommet i, où k=Q->param.i[1]. Si rep[i][j]<0, c'est que le
  père j de i n'existe pas (i est une racine de la forêt j par exemple).
*/
{
  if(Q->code==QUERY_INIT){ // calcule Q->n et rep[i][0..k-1]
    SET_n(Q->param.i[0]);
    int const k=Q->param.i[1];
    if(k<1) RET_n(0);       // il faut k>0
    NEW_REP(Q,k,rep);
    NALLOCZ(int,P,Q->n,_i); // P=permutation aléatoire
    NALLOC(int,T,max(2,Q->n));     // T=arbre aléatoire
    int dyckParam=max(1,Q->n-1);

    for(int t=0;t<k;){ // pour chaque arbre
      Dyck(&Q->rng,T,dyckParam,1,DYCK_TREE); // calcule un arbre aléatoire T
      T[0]=0; // racine = 0 plutôt que -1, car P[-1] n'existe pas !
      for(int v=0;v<Q->n;v++) rep[P[v]][t]=P[T[v]]; // copie et permute le père
      rep[P[0]][t]=-1; // père de la racine = -1
      if(++t<k) PermuteR(&Q->rng,P,Q->n); // si pas fini, on permute aléatoirement P
    }

    free(T);
    free(P);
    return 0;
  }

  return graphaux_rep(Q, Q->data);
}


int cactus(query* Q)
/*
  rep[i][0..1] sont les 2 pères du sommet i. L'algorithme est le
  même que pour un outerplanar (soit un k-page avec k=1) sauf qu'un
  sommet u démarrant une nouvelle branche ne peut avoir qu'au plus
  seul voisin z dans la branche précédante. Mais cela ne suffit
  pas. Il faut de plus qu'aucun sommet entre z et T[u] n'ait déjà de
  voisin dans sa branche précédante.
*/
{
  if(Q->code==QUERY_INIT){
    SET_n(Q->param.i[0]);
    int u,z,t;
    NEW_REP(Q,2,rep);
    NALLOC(int,T,max(2,Q->n)); // T=arbre DFS aléatoire
    Dyck(&Q->rng,T,max(1,Q->n-1),1,DYCK_TREE); // calcule un arbre DFS aléatoire T
    for(u=0;u<Q->n;u++) rep[u][0]=T[u],rep[u][1]=-1; // père0 = T[u], père1 = -1 au départ
    for(u=1;u<Q->n;u++){ // parcourt les sommets u de T selon le DFS, sauf la racine
      if(u-T[u]>1){ // ici u démarre une nouvelle branche
        z=u-1; // z=dernier sommet de la branche précédante
        t=0; // t=sommet de la branche vers lequel u va pointer
        while(z!=T[u]){
          if((t==0)&&RANDbit_r(&Q->rng)) t=z; // u veut choisir z
          if((t)&&(rep[z][1]>0)) t=0; // pas bon, z dessous t à déjà un voisin
          z=T[z]; // sommet suivant de la branche
        }
        if(t) rep[u][1]=t; // c'est bon, u peut choisir t
      }
    }
    free(T);
    return 0;
  }

  return graphaux_rep(Q, Q->data);
}


int rarytree(query* Q)
/*
  Utilise rep[0] pour le père. Les sommets sont numérotés selon un
  DFS modifié : on pose les fils avant la récursivité (voir Dyck()).
*/
{
  if(Q->code==QUERY_INIT){
    int const n=Q->param.i[0]; if(n<=0) RET_n(0);
    int const z=Q->param.i[2]; if((z!=0)&&(z!=1)) FatalError(GGERR_INVALID_PARAMETER); // z=0 ou 1
    int b=Q->param.i[1]; if(b<2) FatalError(GGERR_INVALID_PARAMETER);
    int *B=Dyck(&Q->rng,NULL,n,b-1,DYCK_KTREE); // B=arbre b-aire aléatoire avec n noeuds internes
    SET_n(b*n+1+z);
    NEW_REP(Q,1,rep);
    for(b=0;b<Q->n-z;b++) rep[b][0]=B[b]; // copie l'arbre B dans rep, |B|=N-z
    free(B);
    if(z) rep[Q->n-1][0]=0; // le dernier sommet pointe vers la racine 0
    return 0;
  }

  return graphaux_rep(Q, Q->data);
}


int ktree(query* Q)
/*
  rep[i][0...k[ sont les k pères du sommet i. Cette fonction utilise un
  3e paramètre caché, Q->param.i[2] qui vaut 0, 1 ou 2 suivant s'il faut
  générer un arbre aléatoire (ktree), un chemin (kpath) ou une étoile
  (kstar).
*/
{
  if(Q->code==QUERY_INIT){ // calcule Q->n et rep[i][0..k[
    int const n=Q->param.i[0], k=Q->param.i[1];
    if((k<0)||(n<=k)) FatalError(GGERR_INVALID_PARAMETER);
    SET_n(n);
    NEW_REP(Q,k,rep);
    if(k==0) return 0;

    int t,p,w,x,y,*T;
    if(Q->param.i[2]==0) T=Dyck(&Q->rng,NULL,max(1,Q->n-k-1),1,DYCK_TREE); // arbre de n-k noeuds
    if(Q->param.i[2]==1) ALLOCZ(T,Q->n-k,_i-1); // chemin de n-k noeuds
    if(Q->param.i[2]==2) ALLOC0(T,Q->n-k); // une étoile à n-k noeuds

    /* Chacun des k+1 sommets de la racine (numéros de 0 à k) ont pour
       pères tous les autres sommets (=> clique) */

    for(t=0;t<=k;t++) // pour les k+1 sommets
      for(p=0;p<k;p++) // pour les k pères 0..k-1
        rep[t][p]=(t+p+1)%(k+1); // il faut sauter t

    /* On utilise le fait que les noeuds de T forment un DFS. En
       traitant les sommets dans l'ordre on est sûr que le père est
       déjà traité */

    for(t=k+1;t<Q->n;t++){ /* on démarre à k+1, les k+1 sommets de la racine sont
                              déjà traités, tout sommet a donc une racine */
      p=T[t-k]; // p=noeud père du sommet t du graphe
      w=randomu_r(&Q->rng,k+1); // indice d'un des sommets du noeud père qui ne sera pas choisi
      p += k; // p=nom réel du père dans le graphe
      rep[t][0]=p; // remplit avec le père lui-même
      x=0; // x=indice des pères pour rep[p], x=0..k-1
      y=(w>0)? 1:0; // y=prochain indice des pères pour rep[t]. Si w=0 on écrase le père
      while(x<k && y<k){
        rep[t][y]=rep[p][x++];
        if(w!=x) y++;
      }
    }

    free(T);  // libère l'arbre
    SimplifyRep(Q->directed, Q->n, k, rep); // supprime les arêtes redondantes
    return 0;
  }

  return graphaux_rep(Q, Q->data);
}


int kpage(query* Q)
/*
  Utilise rep[] pour la représentation implicite. Chaque sommet i
  possède 2k pères: rep[i][2p] et rep[i][2p+1] sont les 2 pères du
  sommet i de la page p (p-ème outerplanar), p=0...k-1. Pour le
  générer, on fait l'union de k outerplanars connexes enracinés et
  plan ("outer-plan" en fait). Chacun est numérotés selon un parcours
  de la face extérieure avec une permutation circulaire aléatoire,
  sauf le premier. Pour l'adjacence on fait comme pour un graphe
  d'arboricité 2k. Le pagenumber d'un ne peut dépasser ceil(n/2), mais
  des valeurs de k plus grandes sont quand même autorisées.

  Le tirage de chaque outerplanar est construit à partir d'un arbre
  bicolorié (couleur 0 ou 1). Le 2e parent de u existe si u est
  colorié (disons à 1). Il vaut alors le prochain sommet non-related
  de u. On ne tient pas compte de la dernière branche, ces sommets
  n'ayant jamais de 2e parent. Ce tirage est uniforme sur les
  "outer-plan" connexes.
*/
{
  if(Q->code==QUERY_INIT){
    SET_n(Q->param.i[0]);
    int u,p,q,t,z,k,c;
    k=Q->param.i[1]; // k=nombre de pages <= ceil{n/2}
    if(k<1) RET_n(0); // il faut k>0
    NEW_REP(Q,k<<1,rep);
    NALLOC(int,T,max(2,Q->n)); // T=arbre aléatoire
    int dyckParam=max(1,Q->n-1);
    /*
      On veut, pour chaque page p:
      rep[u][2p+0]=père1 de u
      rep[u][2p+1]=père2 de u
    */

    for(p=q=0;p<k;p++,q++){ // pour chaque page p=0...k-1. Attention! q=2*p
      Dyck(&Q->rng,T,dyckParam,1,DYCK_TREE); // calcule un arbre DFS aléatoire T

      // c=permutation circulaire aléatoire pour les noms de sommets
      if(p) c=randomu_r(&Q->rng,Q->n); else c=0; // aucune permutation pour p=0

      // calcule le père1 des sommets, le père dans T
      rep[c][q]=-1; // la racine n'a pas de père
      for(t=1;t<Q->n;t++) // parcourt les sommets t de T selon le DFS, sauf la racine
        rep[(t+c)%Q->n][q]=(T[t]+c)%Q->n;

      // calcule le père2 des sommets

      /* Principe: le sommet courant est t. Chaque fois qu'on démarre
         une nouvelle branche (t-T[t]>1), alors on parcourt les
         sommets u allant de t-1 à T[t] non compris (la branche donc)
         et décide pour chaque u de le connecter ou pas vers t (t qui
         est donc le prochain non-related de u). NB: On ne parcourt
         qu'au plus deux fois chacun des sommets. */

      q++; // pour le père2
      rep[c][q]=-1; // la racine n'a pas de père
      for(t=1;t<Q->n;t++){ // parcourt les sommets t de T selon le DFS, sauf la racine
        u=(t+c)%Q->n; // u=sommet du graphe correspondant à t
        rep[u][q]=-1; // par défaut, pas de père2
        if(t-T[t]>1){ // ici t démarre une nouvelle branche
          z=t-1; // z=dernier sommet de la branche précédante
          while(z!=T[t]){ // z parcourt la branche précédante
            if(RANDbit_r(&Q->rng)) rep[(z+c)%Q->n][q]=u; // ajoute un voisin vers u si coloré
            z=T[z]; // z descend le long de la branche
          }
        }
      }
    }

    /*DEBUG(
      for(p=0;p<k;p++){
        printf("――――――――――\n");
        printf("page %d:\n",p);
        for(u=0;u<Q->n;u++)
          printf("%d: %d %d\n",u,rep[u][2*p],rep[u][2*p+1]);
      }
      printf("――――――――――\n");
    );*/

    free(T);
    return 0;
  }

  return graphaux_rep(Q, Q->data);
}
