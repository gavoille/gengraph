#include "algos.h"
#include "../graph.h"


void kColorSat(HM_OStream * out, graph* G, int k)
/*
  Affiche les contraintes SAT pour la k-coloration de G au format
  Dimacs. Attention ! G est modifié (manque la moitié de ses arcs).

  Le nombre de variables est n*k.
  Le nombre de clause est n+m*k.
*/
{
  if(G==NULL) return;
  int const n=G->n;
  int const m=CountEdges(G);
  int c,u,i,d;

  hm_printf(out, "p cnf %d %d\n",n*k,n+m*k);

  /*
    Variables: chaque sommet i a k variables numérotés x(i,c) avec
    i=0..n-1 et c=0..k-1. Il faut x(i,c)>0. On pose x(i,c)=1+k*i+c.

    Contraintes sommets: il faut x(i,0) v ... v x(i,k-1), et la
    conjonction pour tous les sommets.

    Containtes arêtes: pour chaque arête {i,j} et couleur c il ne faut
    pas que x(i,c)=x(j,c). Autrement dit il faut -x(i,c) v -x(j,c). Il
    faut la conjonction de toutes les couleurs c et toutes les arêtes
    {i,j}.
  */

  // liste chaque sommet
  for(u=0;u<n;u++){
    for(c=0;c<k;c++) hm_printf(out, "%d ",1+u*k+c);
    hm_printf(out, "0\n");
  }

  HalfGraph(G,0); // enlève la moitié des arcs

  // liste chaque arc
  for(u=0;u<n;u++){
    d=G->d[u];
    for(i=0;i<d;++i)
      for(c=0;c<k;c++)
        hm_printf(out, "-%d -%d 0\n",1+u*k+c,1+G->L[u][i]*k+c);
  }
}


void kIndepSat(HM_OStream * out, graph* G, int k)
/*
  Affiche les contraintes SAT au format Dimacs pour ensemble
  indépendant de taille k pour le graphe G. Attention ! G est modifié
  (manque la moitié de ses arcs).

  Variables:

    Pour chaque i=0..n-1:
    X(i)=1 ssi le sommet i est dans l'ensemble indépendant.
    Si i-j est une arête alors -X(i) v -X(j).
    NB: pour Vertex Cover, il faudrait suffit d'ajouter X(i) v X(j).

    Pour chaque t=0..n et b=0..k:
    Y(t,b)=1 ssi la somme des t variables X_0+...+X(t-1) est au
    moins b. On a:

       Y(n,k) = 1
       Y(t,0)=1 pour tout t>=0
       Y(t,b)=0 pour tout 0<=t<b et b>0
       Y(t,b) => Y(t-1,b) v (Y(t-1,b-1) ^ X(t-1))

       <=> -Y(t,b) v Y(t-1,b) v Y(t-1,b-1) ET
           -Y(t,b) v Y(t-1,b) v X(t-1)

    #variables X(i): n
    #variables Y(t,b): (n+1)*(k+1)
    #variables totales: n+(n+1)*(k+1)
*/
{
  if(G==NULL) return;

  int const n=G->n;
  int const m=CountEdges(G);
  int i,j,t,d,b;

  // il faut entrer le nombre exact de variables et de clauses
  hm_printf(out, "p cnf %d %d\n",n+(n+1)*(k+1),m+n+2+k*(k+1)/2+k*(2*n+1-k));

  /* numéros des variables: attention de ne surtout pas utiliser la
     variable numéro 0 qui signifie "fin de ligne" */

#define X(i)   ((i)+1)             // numéro de la variable X(i)
#define Y(t,b) (n+1+(t)*(k+1)+(b)) // numéro de la variable Y(t,b)

  HalfGraph(G,0); // rend le graphe simple et asymétrique

  // pour chaque arêtes i-j: -X(i) v -X(j)
  // #clauses: m
  for(i=0;i<n;++i){
    d=G->d[i];
    for(j=0;j<d;j++)
      hm_printf(out, "-%d -%d 0\n",X(i),X(G->L[i][j]));
  }

  // Y(n,k)=1
  // #clause: 1
  hm_printf(out, "%d 0\n",Y(n,k));

  // cas b=0 et t>=0: Y(t,0)=1
  // #clauses: n+1
  for(t=0;t<=n;t++) hm_printf(out, "%d 0\n",Y(t,0));

  // cas b>=1 et 0<=t<b: Y(t,b)=0
  // #clauses: 1+2+3+...+k = k*(k+1)/2
  for(b=1;b<=k;b++)
    for(t=0;t<b;t++)
      hm_printf(out, "-%d 0\n",Y(t,b));

  // cas b>=1 et t>=b: récurrence
  // #clauses: 2*∑_{b=1}^k (n-b+1) = 2*(n+1)*k - k(k+1) = k*(2*n+1-k)
  for(b=1;b<=k;b++)
    for(t=b;t<=n;t++){
      hm_printf(out, "-%d %d %d 0\n",Y(t,b),Y(t-1,b),Y(t-1,b-1));
      hm_printf(out, "-%d %d %d 0\n",Y(t,b),Y(t-1,b),X(t-1));
    }

#undef X
#undef Y
}
