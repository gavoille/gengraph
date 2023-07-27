#include "filters.h"
#include "settings.h"
#include "util_graph.h"
#include "range.h"
#include "graph_path.h"
#include "path_finding.h"
#include "cli.h"


filter_query FILTER;


/***********************************
         Fonctions de test
***********************************/

bool ftest_minus(query * Q)
/*
  Retourne VRAI ssi G n'est pas dans le groupe GG, c'est-à-dire G
  n'est isomorphe à aucun graphe de GG.
*/
{
  graph_group GG=FILTER.param->GG;
  for(int i=0;i<GG.n;i++){
    int *P=Isomorphism(Q->G,GG.g[i].G);
    free(P);
    if(P!=NULL) return false;
  }
  return true;
}


bool ftest_minus_id(query * Q)
/*
  Retourne VRAI ssi F2 ne contient aucun graphe d'identifiant égal à
  celui de G. La complexité est en O(log|F2|). Il est important que F2
  soit triée par ordre croissant des ID.
*/
{
  graph_group GG=FILTER.param->GG;
  return BSEARCH(&Q->id,GG.g,GG.n,fcmp_int)==NULL;
}


bool ftest_unique(query * Q)
/*
  Retourne VRAI ssi le sous-groupe allant des indices i+1 à GG.n ne contient
  pas G, où i=FILTER.param->i[0].

  Effet de bord: FILTER.param->i[0] est incrémenté.
*/
{
  int i = ++FILTER.param->i[0];
  int *P;

  for(;i<FILTER.GG.n;i++){
    P=Isomorphism(Q->G,FILTER.GG.g[i].G);
    free(P);
    if(P!=NULL) return false;
  }

  return true;
}


bool ftest_minor(query * Q)
/* Retourne VRAI ssi H est mineur de G. */
{
  int *T=Minor(FILTER.param->G,Q->G);
  if(T==NULL) return false;
  free(T);
  return true;
}


bool ftest_minor_inv(query * Q)
{
  int *T=Minor(Q->G,FILTER.param->G);
  if(T==NULL) return false;
  free(T);
  return true;
}


bool ftest_sub(query * Q)
/* Retourne VRAI ssi H est sous-graphe de G avec même nb de sommets. */
{
  graph* C=Subgraph(FILTER.param->G,Q->G);
  if(C==NULL) return false;
  free_graph(C);
  return true;
}


bool ftest_sub_inv(query * Q)
{
  graph* C=Subgraph(Q->G,FILTER.param->G);
  if(C==NULL) return false;
  free_graph(C);
  return true;
}


bool ftest_isub(query * Q)
/* Retourne VRAI ssi H est sous-graphe induit de G. */
{
  int *C=InducedSubgraph(FILTER.param->G,Q->G);
  if(C==NULL) return false;
  free(C);
  return true;
}


bool ftest_isub_inv(query * Q)
{
  int *C=InducedSubgraph(Q->G,FILTER.param->G);
  if(C==NULL) return false;
  free(C);
  return true;
}


bool ftest_iso(query * Q)
/* Retourne VRAI ssi H est isomorphe à G. */
{
  int *T=Isomorphism(FILTER.param->G,Q->G);
  if(T==NULL) return false;
  free(T);
  return true;
}


bool ftest_id(query * Q)
{ return InRange(Q->id,FILTER.param->i); }


bool ftest_vertex(query * Q)
{ return InRange(Q->G->n,FILTER.param->i); }


bool ftest_edge(query * Q)
{ return InRange(CountEdges(Q->G),FILTER.param->i); }


bool ftest_degmax(query * Q)
{ return InRange(ExtremeDegree(Q->G,true),FILTER.param->i); }


bool ftest_degmin(query * Q)
{ return InRange(ExtremeDegree(Q->G,false),FILTER.param->i); }


bool ftest_deg(query * Q)
{
  int u,n=Q->G->n;
  bool b=true;
  for(u=0;u<n && b;u++) b=InRange(Q->G->d[u],FILTER.param->i);
  return b;
}


bool ftest_degenerate(query * Q)
{
  int x;
  free(Prune(Q->G,&x,0));
  return InRange(x,FILTER.param->i);
}


bool ftest_gcolor(query * Q)
{
  int *T=Prune(Q->G,NULL,0);
  int *C=GreedyColor(Q->G,T);
  free(T);
  free(C);
  return InRange(1+Q->G->int1,FILTER.param->i);
}


bool ftest_component(query * Q)
{
  param_dfs *p=dfs(Q->G,0,NULL);
  int c=p->nc; // nb de cc
  free_param_dfs(p);
  return InRange(c,FILTER.param->i);
}


bool ftest_forest(query * Q)
{
  param_dfs *p=dfs(Q->G,0,NULL);
  int c=p->nc; // nb de cc
  free_param_dfs(p);
  return InRange(c,FILTER.param->i)&&(CountEdges(Q->G)==Q->G->n-c);
}


bool ftest_cutvertex(query * Q)
{
  param_dfs *p=dfs(Q->G,0,NULL);
  int x=p->na;
  free_param_dfs(p);
  return InRange(x,FILTER.param->i);
}


bool ftest_biconnected(query * Q)
{
  param_dfs *p=dfs(Q->G,0,NULL);
  int b=(p->nc==1)&&(p->na==0)&&(Q->G->n>2);
  free_param_dfs(p);
  return b;
}


static inline bool ftest_ps1xx(graph* G, int version)
{
  path *P=new_path(G,NULL,G->n);
  int v=PS1(G,P,version);
  free_path(P);
  return v;
}

bool ftest_ps1(query * Q) { return ftest_ps1xx(Q->G,0); }
bool ftest_ps1b(query * Q) { return ftest_ps1xx(Q->G,1); }
bool ftest_ps1c(query * Q) { return ftest_ps1xx(Q->G,2); }
bool ftest_ps1x(query * Q) { return ftest_ps1xx(Q->G,3); }


bool ftest_radius(query * Q)
{
  param_bfs *p;
  int const n=Q->G->n;
  int x=n,u;

  for(u=0;u<n;u++){
    p=bfs(Q->G,u,NULL);
    if(x>=0){
      if(p->n<n) x=-1;
      else x=min(x,p->radius);
    }
    free_param_bfs(p);
  }
  return InRange(x,FILTER.param->i);
}


bool ftest_girth(query * Q)
{
  param_bfs *p;
  int const n=Q->G->n;
  int x=1+n;
  for(int u=0;u<n;u++){
    p=bfs(Q->G,u,NULL);
    if(p->cycle>0) x=min(x,p->cycle);
    free_param_bfs(p);
  }
  if(x>n) x=-1;
  return InRange(x,FILTER.param->i);
}


bool ftest_diameter(query * Q)
{
  param_bfs *p;
  int x=-1;
  int const n=Q->G->n;
  for(int u=0;u<n;u++){
    p=bfs(Q->G,u,NULL);
    if(p->n==n) x=max(x,p->radius);
    free_param_bfs(p);
  }
  return InRange(x,FILTER.param->i);
}


bool ftest_hyper(query * Q)
{
  param_bfs *p;
  int const n=Q->G->n;
  int u,v,x,y,d1,d2,d3,h=0;
  NALLOC(int*,D,n);

  // calcule la matrice de distance D[][]
  for(u=0;u<n;u++){
    p=bfs(Q->G,u,NULL); // Dijkstra
    D[u]=p->D;
    if(p->n<n){ // remplace -1 par +∞
      for(v=0;v<n;v++) if(p->D[v]<0) p->D[v]=INT_MAX;
    }
    p->D=NULL;
    free(p); // efface p, mais pas p->D
  }

  // pour tous les quadruplets {u,v,x,y}
  for(u=0;u<n;u++)
    for(v=u+1;v<n;v++)
      for(x=v+1;x<n;x++)
        for(y=x+1;y<n;y++){
          d1=D[u][v]+D[x][y];
          d2=D[u][x]+D[v][y];
          d3=D[u][y]+D[v][x];
          if(d1<d2) SWAP(d1,d2);
          if(d1<d3) SWAP(d1,d3);
          if(d2<d3) d2=d3; // on se fiche de d3
          if(d1-d2>h) h=d1-d2;
        }

  FREE2(D,n); // efface la matrice de distances
  if(h==INT_MAX) h=-1; // cela ne peut jamais arriver
  return InRange(h,FILTER.param->i);
}


bool ftest_tw(query * Q)
{ return InRange(Treewidth(Q->G,1),FILTER.param->i); }


bool ftest_tw2(query * Q)
{ return Treewidth(Q->G,0)<=2; }


bool ftest_rename(query * Q)
{
  Q->id=SETT.shift;
  ++SETT.shift;
  return true;
}


static graph_group Filter(graph_group GG, ftest_t * f, bool invert)
/*
  Renvoie GG filtré par f. Dans le sous-groupe sGG renvoyé, il faudra libérer
  sGG.g seulement.

  Effet de bord : si FILTER.printVal est vrai, alors dans les graphes filtrés
  G on met dans G->int1 la valeur du paramètre (FILTER.cvalue).
*/
{
  graph_group sGG = new_graph_group(GG.n);
  sGG.n = 0;
  for (int i = 0; i < GG.n; ++i) {
    query Q = { .id = GG.g[i].id, .G = GG.g[i].G };
    if (f(&Q) != invert) {
      GG.g[i].id = Q.id; // pour ftest_rename()
      if (FILTER.printVal) GG.g[i].G->int1 = FILTER.cvalue;
      sGG.g[sGG.n] = GG.g[i];
      ++sGG.n;
    }
  }
  REALLOC(sGG.g, sGG.n);
  return sGG;
}


void ApplyFilter(bool invert, int index)
/*
  Applique le filtre FILTER.ftest au groupe de graphes FILTER.GG, et affiche
  le groupe sGG résultant. On affiche aussi le nombre de graphes obtenus et
  la ligne de commande (sous forme de commentaire). Si index>=0, alors
  CLI.argv[index] donne le paramètre.

  Effet de bord : FILTER.GG est libéré.
*/
{
  graph_group sGG = Filter(FILTER.GG, FILTER.ftest, invert);

  printf("// #graphs: %d\n// generated by: %s\n", sGG.n, GetInvocationCmd().s);
  if (index >= 0 && FILTER.printVal) { // on affiche la valeur de chaque graphe
    for (int i = 0; i < sGG.n; ++i) {
      printf("[%d] %s: %d\n", sGG.g[i].id, CLI.argv[index], sGG.g[i].G->int1);
    }
  }
  else PrintGroup(sGG); // ou bien on affiche le graphe

  free(sGG.g);
  free_graph_group(FILTER.GG);
}
