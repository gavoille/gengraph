#include "settings.h"
#include "graph_conv.h"
#include "graph_ops.h"
#include "format.h"


void PrintGraphList(graph const* G)
/*
  Affiche le graphe G sous la forme d'une liste d'adjacence. Tient
  compte de SETT.shift et de SETT.vertex0.
*/
{
  if(G==NULL){ printf("NULL\n"); return; }
  int const n=(SETT.vertex0<0)?G->n:SETT.vertex0+1;
  int u,d,i;

  for(u=(SETT.vertex0<0)?0:SETT.vertex0;u<n;u++){
    printf("%d:",u+SETT.shift);
    for(i=0,d=G->d[u];i<d;i++){
      printf(" %d",G->L[u][i]+SETT.shift);
    }
    printf("\n");
  }
  return;
}


void PrintGraphMatrix(graph const* G)
/*
  Affiche le graphe G sous la forme d'une matrice d'adjacence complète
  ou triangulaire supérieure (en tenant compte du SETT.format : smatrix ou
  matrix). La complexité en espace est seulement de O(n).
*/
{
  int u,d,i,z,t;
  int const n=G->n;

  NALLOC0(int,M,n);
  t=(SETT.format==GG_F_SMATRIX);

  for(u=z=0;u<n;u++){
    if(t) z=u;
    for(i=0,d=G->d[u];i<d;M[G->L[u][i++]]=1);
    for(i=0;i<n;i++)
      if(i<z) printf(" ");
      else printf("%c",'0'+M[i]);
    for(i=0;i<d;M[G->L[u][i++]]=0); // remet rapidement M[] tout à 0
    printf("\n");
  }

  free(M);
  return;
}


void PrintGraph(graph* G)
/*
  Affiche un graphe au format standard sous forme compacte.
  N'affiche rien si le graphe est vide ou si G=NULL. Utilise SETT.width.
  Effet de bord : le graphe est trié par ordre croissant, et donc
  G->sort vrai en sortie.
*/
{
  if((G==NULL)||(G->n<=0)) return; // ne rien faire si le graphe est vide

  SortGraph(G); // ordre croissant
  int const n=G->n;
  NALLOC0(int,P,n); // P[u]=0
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
    while((v<u)&&(P[u]<G->d[u])) v=G->L[u][P[u]++];
    if(v<u){ // on n'a pas trouvé v => fin d'un chemin
      if(G->d[u]==0 && (G->sym || isol[u])){ // cas des sommets isolés
        printf(ligne==0? "%d" : " %d",u);
        if(++ligne==SETT.width){ printf("\n"); ligne=0; }
      }
      if(u==i) ++i;
      u=i;
    }
    else{ // u a un voisin v>u
      if(ligne==0) printf("%d",u);
      else if(u==i) printf(" %d",u); // on affiche la tête
      printf("-%s%d",(G->sym)?"":">",v); // on affiche -v ou ->v
      if(++ligne==SETT.width){ printf("\n"); ligne=0; }
      if(G->sym && u==v && P[u]<G->d[u] && G->L[u][P[u]]==u) ++P[u]; // boucles en non orienté
      u=v; // on continue avec v
    }
  }

  if(ligne>0) printf("\n"); // newline si fini avant la fin de ligne
  free(P);
  free(isol);
}

void PrintGroup(graph_group GG)
/*
  (Fonction non utilisée)
  Affiche un groupe de graphes au format standard en utilisant PrintGraph().
*/
{
  for(int k=0;k<GG.n;k++){
    printf("[%d] ",GG.g[k].id);
    PrintGraph(GG.g[k].G);
  }
}


void PrintMorphism(cstring s, int const* P, int n)
/*
  Affiche le tableau P de n éléments sous la forme :
  0->i0   1->i1 ... 7->i7
  8->i8   9->i9 ...
  ...
  où i_j=P[i].
*/
{
  int const k=8; // nombre de "->" affichés par ligne
  printf("%s",s);
  for(int i=0;i<n;i++)
    printf("%d->%d%s",i,P[i],(((i%k)<(k-1))&&(i<n-1))?"\t":"\n");
}
