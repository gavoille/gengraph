#include "settings.h"
#include "graph_output.h"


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
    printf("%i:",u+SETT.shift);
    for(i=0,d=G->d[u];i<d;i++){
      printf(" %i",G->L[u][i]+SETT.shift);
    }
    printf("\n");
  }
  return;
}


void PrintGraphMatrix(graph const* G)
/*
  Affiche le graphe G sous la forme d'une matrice d'adjacence complète
  ou triangulaire supérieure (en tennant compte du SETT.format, smatrix ou
  matrix). La complexité en espace est seulement de O(n).
*/
{
  int u,d,i,z,t;
  int const n=G->n;

  NALLOCZ(int,M,n,0);
  t=(SETT.format==F_smatrix);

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


void PrintOneGraph(graph* G)
/*
  Affiche un graphe au format standard sous forme compacte.
  Utilisé par PrintGraph ci-dessous.
  N'affiche rien si le graphe est vide ou si G=NULL. Utilise SETT.width.
  Effet de bord : le graphe est trié par ordre croissant, et donc
  G->sort vrai en sortie.
  Si le graphe est asymétrique, des sommets peuvent être affichés comme
  sommets isolés alors qu'ils ne le sont pas.
*/
{
  if((G==NULL)||(G->n<=0)) return; // ne rien faire si le graphe est vide

  SortGraph(G,0); // ordre croissant
  int n=G->n;
  NALLOCZ(int,P,n,0); // P[u]=0
  int i,u,v,ligne;
  i=u=ligne=0;
  v=-1;
  while(i<n){
    // si u==i, alors u=tête d'un nouveau chemin
    while((v<u)&&(P[u]<G->d[u])) v=G->L[u][P[u]++];
    if(v<u){ // on n'a pas trouvé v => fin d'un chemin
      if(G->d[u]==0){ // cas des sommets isolés
        printf(ligne==0? "%d" : " %d",u);
        if(++ligne==SETT.width){ printf("\n"); ligne=0; }
      }
      u=(i+=(u==i));
      v=-1;
    }
    else{ // u a un voisin v>u
      if(ligne==0) printf("%d",u);
      else if(u==i) printf(" %d",u); // on affiche la tête
      printf("-%s%d",(G->sym)?"":">",v); // on affiche -v ou ->v
      if(++ligne==SETT.width){ printf("\n"); ligne=0; }
      u=v; // on continue avec v
      v=-1;
    }
  }

  if(ligne>0) printf("\n"); // newline si fini avant la fin de ligne
  free(P);
}

void PrintGraph(graph* G)
/*
  Affiche un graphe ou une famille de graphes au format standard sous
  forme compacte, en utilisant PrintOneGraph().
  Effet de bord : le graphe est trié par ordre croissant, et donc
  G->sort vrai en sortie.
*/
{
  if(G==NULL) return;
  if(G->f<=0){
    PrintOneGraph(G);
  }else{
    for(int k=0;k<G->f;k++){
      printf("[%i] ",G->G[k]->id);
      PrintOneGraph(G->G[k]);
    }
    G->sort=true; // effet de bord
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
    printf("%i->%i%s",i,P[i],(((i%k)<(k-1))&&(i<n-1))?"\t":"\n");
}
