#include "filters.h"
#include "settings.h"
#include "util.h"
#include "range.h"
#include "path_finding.h"
#include "cli.h"


int CVALUE;


/***********************************
         Fonctions de test
***********************************/

int ftest_minus(graph* G)
/*
  Retourne VRAI ssi G n'est pas dans la famille F, c'est-à-dire G
  n'est isomorphe à aucun graphe de F.
*/
{
  graph* F=MEM(SETT.fParam,0,graph*);
  if(F==NULL) return (G==NULL);

  int i,*P;
  for(i=0;i<F->f;i++){
    P=Isomorphism(G,F->G[i]);
    free(P);
    if(P!=NULL) return 0;
  }

  return 1;
}


int ftest_minus_id(graph* G)
/*
  Retourne VRAI ssi F2 ne contient aucun graphe d'identifiant égale à
  celui de G. La complexité est en O(log|F2|). Il est important que F2
  soit triée par ordre croissant des ID.
*/
{
  graph* F=MEM(SETT.fParam,0,graph*);
  if(F==NULL) return 0;
  return (BSEARCH(&G,F->G,F->f,fcmp_graphid)==NULL);
}


int ftest_unique(graph* G)
/*
  Retourne VRAI ssi la sous-famille F allant des indices i+1 à F->f ne contient
  pas G, où i=MEM(SETT.fParam,0,int).

  Effet de bord: MEM(SETT.fParam,0,int) est incrémenté.
*/
{
  int i = (MEM(SETT.fParam,0,int) += 1);
  int *P;

  for(;i<SETT.family->f;i++){
    P=Isomorphism(G,SETT.family->G[i]);
    free(P);
    if(P!=NULL) return 0;
  }

  return 1;
}


int ftest_minor(graph* G)
/*
  Retourne VRAI ssi H est mineur de G.
*/
{
  int *T=Minor(MEM(SETT.fParam,0,graph*),G);
  if(T==NULL) return 0;
  free(T);
  return 1;
}


int ftest_minor_inv(graph* G)
{
  int *T=Minor(G,MEM(SETT.fParam,0,graph*));
  if(T==NULL) return 0;
  free(T);
  return 1;
}


int ftest_sub(graph* G)
/*
  Retourne VRAI ssi H est sous-graphe de G avec même nb de sommets.
*/
{
  graph* C=Subgraph(MEM(SETT.fParam,0,graph*),G);
  if(C==NULL) return 0;
  free_graph(C);
  return 1;
}


int ftest_sub_inv(graph* G)
{
  graph* C=Subgraph(G,MEM(SETT.fParam,0,graph*));
  if(C==NULL) return 0;
  free_graph(C);
  return 1;
}


int ftest_isub(graph* G)
/*
  Retourne VRAI ssi H est sous-graphe induit de G.
*/
{
  int *C=InducedSubgraph(MEM(SETT.fParam,0,graph*),G);
  if(C==NULL) return 0;
  free(C);
  return 1;
}


int ftest_isub_inv(graph* G)
{
  int *C=InducedSubgraph(G,MEM(SETT.fParam,0,graph*));
  if(C==NULL) return 0;
  free(C);
  return 1;
}


int ftest_iso(graph* G)
/*
  Retourne VRAI ssi H est isomorphe à G. Aucun intérêt de faire
  programmer iso-inv.
*/
{
  int *T=Isomorphism(MEM(SETT.fParam,0,graph*),G);
  if(T==NULL) return 0;
  free(T);
  return 1;
}


int ftest_id(graph* G)
{ return InRange(G->id,SETT.fParam); }


int ftest_vertex(graph* G)
{ return InRange(G->n,SETT.fParam); }


int ftest_edge(graph* G)
{ return InRange(nb_edges(G),SETT.fParam); }


int ftest_degmax(graph* G)
{ return InRange(Degree(G,1),SETT.fParam); }


int ftest_degmin(graph* G)
{ return InRange(Degree(G,0),SETT.fParam); }


int ftest_deg(graph* G)
{ int u,b=1,n=G->n;
  for(u=0;(u<n)&&(b);u++) b=InRange(G->d[u],SETT.fParam);
  return b;
}


int ftest_degenerate(graph* G)
{
  int x;
  free(Prune(G,&x,0));
  return InRange(x,SETT.fParam);
}


int ftest_gcolor(graph* G)
{
  int *T=Prune(G,NULL,0);
  int *C=GreedyColor(G,T);
  free(T);
  free(C);
  return InRange(1+G->int1,SETT.fParam);
}


int ftest_component(graph* G)
{
  param_dfs *p=dfs(G,0,NULL);
  int c=p->nc; /* nb de cc */
  free_param_dfs(p);
  return InRange(c,SETT.fParam);
}


int ftest_forest(graph* G)
{
  param_dfs *p=dfs(G,0,NULL);
  int c=p->nc; /* nb de cc */
  free_param_dfs(p);
  return InRange(c,SETT.fParam)&&(nb_edges(G)==G->n-c);
}


int ftest_cutvertex(graph* G)
{
  param_dfs *p=dfs(G,0,NULL);
  int x=p->na;
  free_param_dfs(p);
  return InRange(x,SETT.fParam);
}


int ftest_biconnected(graph* G)
{
  param_dfs *p=dfs(G,0,NULL);
  int b=(p->nc==1)&&(p->na==0)&&(G->n>2);
  free_param_dfs(p);
  return b;
}


static inline int ftest_ps1xx(graph* G, int version)
{
  path *P=new_path(G,NULL,G->n);
  int v=PS1(G,P,version);
  free_path(P);
  return v;
}

int ftest_ps1(graph* G) { return ftest_ps1xx(G,0); }
int ftest_ps1b(graph* G) { return ftest_ps1xx(G,1); }
int ftest_ps1c(graph* G) { return ftest_ps1xx(G,2); }
int ftest_ps1x(graph* G) { return ftest_ps1xx(G,3); }


int ftest_radius(graph* G)
{
  param_bfs *p;
  int const n=G->n;
  int x=n,u;

  for(u=0;u<n;u++){
    p=bfs(G,u,NULL);
    if(x>=0){
      if(p->n<n) x=-1;
      else x=min(x,p->radius);
    }
    free_param_bfs(p);
  }
  return InRange(x,SETT.fParam);
}


int ftest_girth(graph* G)
{
  param_bfs *p;
  int x=1+G->n,u;
  int const n=G->n;
  for(u=0;u<n;u++){
    p=bfs(G,u,NULL);
    if(p->cycle>0) x=min(x,p->cycle);
    free_param_bfs(p);
  }
  if(x>n) x=-1;
  return InRange(x,SETT.fParam);
}


int ftest_diameter(graph* G)
{
  param_bfs *p;
  int x=-1,u;
  int const n=G->n;
  for(u=0;u<n;u++){
    p=bfs(G,u,NULL);
    if(p->n==n) x=max(x,p->radius);
    free_param_bfs(p);
  }
  return InRange(x,SETT.fParam);
}


int ftest_hyper(graph* G)
{
  param_bfs *p;
  int const n=G->n;
  int u,v,x,y,d1,d2,d3,h=0;
  NALLOC(int*,D,n);

  /* calcule la matrice de distance D[][] */
  for(u=0;u<n;u++){
    p=bfs(G,u,NULL); // Dijkstra
    D[u]=p->D;
    if(p->n<n){ /* remplace -1 par +∞ */
      for(v=0;v<n;v++) if(p->D[v]<0) p->D[v]=INT_MAX;
    }
    p->D=NULL;
    free(p); /* efface p, mais pas p->D */
  }

  /* pour tous les quadruplets {u,v,x,y} */
  for(u=0;u<n;u++)
    for(v=u+1;v<n;v++)
      for(x=v+1;x<n;x++)
        for(y=x+1;y<n;y++){
          d1=D[u][v]+D[x][y];
          d2=D[u][x]+D[v][y];
          d3=D[u][y]+D[v][x];
          if(d1<d2) SWAP(d1,d2);
          if(d1<d3) SWAP(d1,d3);
          if(d2<d3) d2=d3; /* on se fiche de d3 */
          if(d1-d2>h) h=d1-d2;
        }

  FREE2(D,n); /* efface la matrice de distances */
  if(h==INT_MAX) h=-1; /* cela ne peut jamais arriver */
  return InRange(h,SETT.fParam);
}


int ftest_tw(graph* G)
{ return InRange(Treewidth(G,1),SETT.fParam); }


int ftest_tw2(graph* G)
{ return (Treewidth(G,0)<=2); }


int ftest_rename(graph* G)
{
  G->id=SETT.shift++;
  return 1;
}


graph* Filter(graph const* F, test* f, int code)
/*
  Étant donné une famille de graphes et une fonction de test f,
  renvoie une sous-famille de graphes G de F telle que f(G) est
  vraie (si code=0) ou faux (si code=1). Attention! si on libère F,
  cela détruit la sous-famille renvoyée.

  Effet de bord: si SETT.pvalue est vrai, alors dans les graphes filtrés
  G on met dans G->int1 la valeur du paramètre, CVALUE.
*/
{
  if((F==NULL)||(F->f==0)) return NULL;
  int i,j,n=F->f;

  graph* const R=new_graph(0);
  ALLOC(R->G,n); /* a priori R est de même taille que F */

  for(i=j=0;i<n;i++){
    if(f(F->G[i])^code){
      R->G[j++]=F->G[i];
      if(SETT.pvalue) F->G[i]->int1=CVALUE;
    }
  }

  REALLOC(R->G,j);
  R->f=j;
  return R;
}


void ApplyFilter(int code, int index)
/*
  Applique le filtre SETT.ftest (avec le code=0 ou 1) à la famille de
  graphes SETT.family (pouvant consiter en un graphe seul), et affiche la
  famille résultante. On affiche aussi le nombre de graphes obtenus et
  la ligne de commande (sous forme de commentaire). Si index>=0, alors
  CLI.argv[index] donne le paramètre.

  Effet de bord: SETT.family est libérée.
*/
{
  graph* R;
  int i;

  if(SETT.family->f==0) SETT.family=Graph2Family(SETT.family); /* transforme en famille si graphe simple */
  R=Filter(SETT.family,SETT.ftest,code); /* calcule la sous-famille */

  printf("// #graphs: %i\n// generated by:",(R==NULL)?0:R->f);
  for(i=0;i<CLI.argc;i++) printf(" %s",CLI.argv[i]);
  printf("\n");
  if((index>=0)&&(SETT.pvalue)) /* on affiche la valeur de chaque graphe */
    for(i=0;i<R->f;i++)
      printf("[%i] %s: %i\n",R->G[i]->id,CLI.argv[index],R->G[i]->int1);
  else PrintGraph(R); /* ou bien on affiche le graphe */

  /* ! aux free() de famille de graphes ! */
  free_graph(SETT.family); /* libère en premier la famille */
  free(R->G); /* libère la sous-famille */
  free(R);
  return;
}
