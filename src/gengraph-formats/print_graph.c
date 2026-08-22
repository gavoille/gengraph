#include "format.h"
#include <gengraph/graph.h>
#include <gengraph/algos/algos.h>


// FONCTIONS DE DÉBOGAGE (éventuellement à supprimer)


void PrintGraph(graph * G)
/*
  Affiche un graphe au format standard sous forme compacte. N'affiche
  rien si le graphe est vide ou si G=NULL. Utilise FORMAT.width. Effet
  de bord : le graphe est trié par ordre croissant, et donc G->sort vrai
  en sortie.
*/
{
  if((G==NULL)||(G->n<=0)) return; // ne rien faire si le graphe est vide

  SortGraph(G); // ordre croissant

  int const n=G->n;
  NALLOC0(int,P,n);

  bool *isol=NULL;
  if(!G->sym){
    ALLOCZ(isol,n,true);
    for(int i=0;i<n;++i)
      for(int a=0;a<G->d[i];++a)
        isol[G->L[i][a]]=false; // marque les sommets en bout d'arc
  }

  int i,u,ligne;
  i=u=ligne=0;
  while(i<n){
    // si u=i, alors u=tête d'un nouveau chemin
    int v=-1;
    if(G->sym) while((v<u)&&(P[u]<G->d[u])) v=G->L[u][P[u]++];
    else if(P[u]<G->d[u]) v=G->L[u][P[u]++];
    if((v<0)||((G->sym)&&(v<u))){ // on n'a pas trouvé v => fin d'un chemin
      if(G->d[u]==0 && (G->sym || isol[u])){ // cas des sommets isolés
        printf(ligne==0? "%d" : " %d",u);
        if(++ligne==FORMAT.width){ printf("\n"); ligne=0; }
      }
      if(u==i) ++i;
      u=i;
    }
    else{ // u a un voisin v>u
      if(ligne==0) printf("%d",u);
      else if(u==i) printf(" %d",u); // on affiche la tête
      printf("-%s%d",(G->sym)?"":">",v); // on affiche -v ou ->v
      if(++ligne==FORMAT.width){ printf("\n"); ligne=0; }
      if(G->sym && u==v && P[u]<G->d[u] && G->L[u][P[u]]==u) ++P[u]; // boucles en non orienté
      u=v; // on continue avec v
    }
  }

  if(ligne>0) printf("\n"); // newline si fini avant la fin de ligne
  free(P);
  free(isol);
}


void PrintGraphList(graph * G)
/*
  Affiche le graphe G sous la forme d'une liste d'adjacence. Tient
  compte de FORMAT.shift et de FORMAT.vertex0.
*/
{
  if(G==NULL){ printf("NULL\n"); return; }
  int const n=(FORMAT.vertex0<0)?G->n:FORMAT.vertex0+1;
  int u,d,i;

  for(u=(FORMAT.vertex0<0)?0:FORMAT.vertex0;u<n;u++){
    printf("%d:",u);
    for(i=0,d=G->d[u];i<d;++i){
      printf(" %d",G->L[u][i]);
    }
    printf("\n");
  }
}


void PrintGraphMatrix(graph * G, bool supTriangle)
/*
  Affiche le graphe G sous la forme d'une matrice d'adjacence complète
  ou triangulaire supérieure (en tenant compte du t : true=smatrix,
  false=matrix). La complexité en espace est seulement de O(n).
*/
{
  int const n=G->n;
  NALLOC0(int,M,n);

  int z=0;
  for(int u=0;u<n;u++){
    int d=G->d[u];
    if(supTriangle) z=u;
    for(int i=0;i<d;++i) ++M[G->L[u][i]];
    for(int i=0;i<n;++i)
      if(i<z) printf(" ");
      else printf(M[i]>9? "+":"%d",M[i]);
    for(int i=0;i<d;++i) M[G->L[u][i]]=0; // remet rapidement M[] tout à 0
    printf("\n");
  }

  free(M);
}
