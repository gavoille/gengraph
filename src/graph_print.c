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
    for(i=0;i<d;M[G->L[u][i++]]=0); /* remet rapidement M[] tout à 0 */
    printf("\n");
  }

  free(M);
  return;
}


void PrintPath(graph const* G, path const* P)
/*
  Affiche le chemin P d'un graphe G.
  Sert pour le débugage.
*/
{
  if((G==NULL)||(P==NULL))
    printf("NULL\n");
  else{
    int i,j,u,d;
    for(i=0;i<P->n;i++)
      if(P->V[P->P[i]]!=i) break;
    if(i<P->n) goto error;
    for(u=0;u<G->n;u++)
      if((P->V[u]>=0)&&(P->P[P->V[u]]!=u)) break;
    if(u<G->n) goto error;
    printf("P->aux:");
    if(P->aux==NULL) printf(" NULL\n");
    else{
      printf("\n");
      for(i=0;i<P->n;i++){
        u=P->P[i];
        d=P->aux[u][0];
        printf("  %i:",u);
        for(j=1;j<=d;j++){
          printf(" %i",P->aux[u][j]);
        }
        printf("\n");
      }
    }
  }
  return;

 error:
  printf("Chemin incohérent.\n");
  return;
}


void PrintGraph(graph* G)
/*
  Affiche un graphe ou une famille de graphes au format standard sous
  forme compacte. N'affiche rien si le graphe est vide ou si
  G=NULL. Utilise SETT.width. Effet de bord: le (ou les) graphes sont triés
  par ordre croissant, et donc G->sort=1 en sortie. Si le graphe est
  asymétrique, des sommets peuvent être affichés comme sommets isolés
  alors qu'ils ne le sont pas.
*/
{
  if(G==NULL) return;

  int u,v,i,k,n,ligne,nk=(G->f>0)?G->f:1;
  graph* H;
  int *P;

  for(k=0;k<nk;k++){

    if(G->f>0){
      H=G->G[k];
      printf("[%i]",H->id);
    }else H=G;
    if(H==NULL || H->n<=0) continue; // ne rien faire si le graphe est vide

    SortGraph(H,0); // ordre croissant
    n=H->n;
    ALLOCZ(P,n,0); // P[u]=0
    i=u=ligne=0;
    v=-1;

    while(i<n){
      /* si u==i, alors u=tête d'un nouveau chemin */
      while((v<u)&&(P[u]<H->d[u])) v=H->L[u][P[u]++];
      if(v<u){ /* on a pas trouvé v => fin d'un chemin */
        if(H->d[u]==0){ /* cas des sommets isolés */
          printf(" %i",u);
          if(++ligne==SETT.width){ printf("\n"); ligne=0; }
        }
        u=(i+=(u==i));
        v=-1;
      }
      else{ /* u a un voisin v>u */
        if((u==i)||(ligne==0)) printf(" %i",u); /* on affiche la tête */
        printf("-%s%i",(H->sym)?"":">",v); /* on affiche -v ou ->v */
        if(++ligne==SETT.width){ printf("\n"); ligne=0; }
        u=v; /* on continu avec v */
        v=-1;
      }
    } /* fin du while */

    if(ligne>0) printf("\n"); /* newline si fini avant la fin de ligne */
    free(P);
  }

  G->sort=1; /* effet de bord */
}


void PrintMorphism(cstring s, int const* P, int n)
/*
  Affiche le tableau P de n éléments sous la forme:
  0->i0   1->i1 ... 7->i7
  8->i8   9->i9 ...
  ...
  où i_j=P[i].
*/
{
  int const k=8; /* nombre de "->" affichés par ligne */
  printf("%s",s);
  for(int i=0;i<n;i++)
    printf("%i->%i%s",i,P[i],(((i%k)<(k-1))&&(i<n-1))?"\t":"\n");
}
