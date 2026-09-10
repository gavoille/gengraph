#include "common.h"
#include "../comput/misc.h"
#include "../comput/query.h"
#include "../comput/sort.h"
#include "../graph.h"
#include "../xy.h"


typedef struct { int u, v; double w; } edge; // une arête avec un poids


static int fcmp_edge_w(void const *P, void const *Q)
/* Compare les poids de deux arêtes. */
{
  edge const *e1 = P, *e2 = Q;
  return dblcmp(e1->w, e2->w);
}

int mst(query* Q)
/*
  Utilise stored().
  Génère directement un graphe Q->G (qui est l'arbre T).

  Algorithme pour calculer l'arbre T (=Q->G):
   1. remplir puis trier le tableau d'arêtes du graphe complet
   2. répéter pour chaque arête u-v, mais pas plus de n-1 fois:
      si u-v ne forme pas un cycle dans T (<=> u,v dans des composantes différentes)
      alors ajouter u-v au graphe T.

  Au final, l'algorithme d'initialisation est en temps O(n^2*log(n)) à
  cause du tri, et en espace O(n^2) à cause du graphe qu'on
  remplit. On pourrait optimiser cette étape de remplissage, mais cela
  reste au moins en n^2*log(n) à cause du tri.
*/
{
  if(Q->code==QUERY_INIT){
    int n=Q->param.i[0];
    SET_n(n);
    InitXY(Q); // génère les points

    NALLOC(edge,E,n*(n-1)/2); // tableau d'arêtes
    int x,y,t=0;

    for(Q->i=0;Q->i<n;Q->i++) // remplit E[]
      for(Q->j=Q->i+1;Q->j<n;Q->j++,t++){
        E[t].u=Q->i;
        E[t].v=Q->j;
        E[t].w=dist_ij(Q);
      }
    QSORT(E,t,fcmp_edge_w); // trie les arêtes de E[] suivant leur poids

    NALLOCZ(int,parent,n,_i); // pour UNION-FIND
    NALLOC0(int,rang,n);

    Q->G=new_fullgraph(n); // graphe complet avec G->d[u]=0 pour AddEdge
    n--; // = nombre d'arêtes qui restent à ajouter à T
    t=0; // indice dans E

    while(n){ // tant qu'il reste une arête à ajouter
      x=UF_Find(E[t].u,parent);
      y=UF_Find(E[t].v,parent);
      if(x!=y){
        UF_Union(x,y,parent,rang);
        AddEdge(Q->G,E[t].u,E[t].v); // ajoute u-v et met à jour la taille des listes
        n--;
      }
      t++;
    }

    // libère les tableaux
    free(parent);
    free(rang);
    free(E);
    GraphRealloc(Q->G,Q->G->d);
  }

  return stored(Q);
}
