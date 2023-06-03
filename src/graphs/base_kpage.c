#include "common.h"
#include "../graph_adjacency.h"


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
  switch(Q->code){

  case QUERY_END:
    free_graph(Q->G); Q->G=NULL;
    return free_rep(Q);

  case QUERY_ADJ:
    return adjacency_rep(Q);

  case QUERY_GRAPH:
    return graph_rep(Q);

  case QUERY_INIT:
    SET_n(Q->param[0]);
    int u,p,q,t,z,k,c;
    k=Q->param[1]; /* k=nombre de pages <= ceil{n/2} */
    if(k<1) RET_n(0); /* il faut k>0 */
    Q->k=(k<<1); // pour adjacency_rep()
    ALLOC2(Q->rep,Q->n,Q->k);
    NALLOC(int,T,Q->n); /* T=arbre aléatoire */
    /*
      On veut, pour chaque page p:
      rep[u][2p+0]=père1 de u
      rep[u][2p+1]=père2 de u
    */

    for(p=q=0;p<k;p++,q++){ /* pour chaque page p=0...k-1. Attention! q=2*p */
      Dyck(T,Q->n-1,1,DYCK_TREE); /* calcule un arbre DFS aléatoire T */

      /* c=permutation circulaire aléatoire pour les noms de sommets */
      if(p) c=randomu(Q->n); else c=0; /* aucune permutation pour p=0 */

      /* calcule le père1 des sommets, le père dans T */
      Q->rep[c][q]=-1; /* la racine n'a pas de père */
      for(t=1;t<Q->n;t++) /* parcourt les sommets t de T selon le DFS, sauf la racine */
        Q->rep[(t+c)%Q->n][q]=(T[t]+c)%Q->n;

      /* calcule le père2 des sommets */

      /* Principe: le sommet courant est t. Chaque fois qu'on démarre
         une nouvelle branche (t-T[t]>1), alors on parcourt les
         sommets u allant de t-1 à T[t] non compris (la branche donc)
         et décide pour chaque u de le connecter ou pas vers t (t qui
         est donc le prochain non-related de u). NB: On ne parcourt
         qu'au plus deux fois chacun des sommets. */

      q++; /* pour le père2 */
      Q->rep[c][q]=-1; /* la racine n'a pas de père */
      for(t=1;t<Q->n;t++){ /* parcourt les sommets t de T selon le DFS, sauf la racine */
        u=(t+c)%Q->n; /* u=sommet du graphe correspondant à t */
        Q->rep[u][q]=-1; /* par défaut, pas de père2 */
        if(t-T[t]>1){ /* ici t démarre une nouvelle branche */
          z=t-1; /* z=dernier sommet de la branche précédante */
          while(z!=T[t]){ /* z parcourt la branche précédante */
            if(RANDbit()) Q->rep[(z+c)%Q->n][q]=u; /* ajoute un voisin vers u si coloré */
            z=T[z]; /* z descend le long de la branche */
          }
        }
      }
    }

    DEBUG(
          for(p=0;p<k;p++){
            ruling("―",10);printf("\n");
            printf("page %i:\n",p);
            for(u=0;u<Q->n;u++)
              printf("%i: %i %i\n",u,Q->rep[u][2*p],Q->rep[u][2*p+1]);
          }
          ruling("―",10);printf("\n");
          );

    free(T);
    return 0;
  }

  return 1;
}
