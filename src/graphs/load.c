#include "common.h"
#include "../graph_adjacency.h"


int load(query* Q)
/*
  Graphe défini par un fichier (ou l'entrée standard). À
  l'initialisation, il est chargé en mémoire dans la variable Q->G de
  type "graph". Suivant la valeur de Q->G->sort, le test d'adjacence
  est linéaire ou logarithmique en min{deg(i),deg(j)}.
*/
{
  switch(Q->code){

  case QUERY_GRAPH:
    // le graphe Q->G existe
    return 0;

  case QUERY_END:
    free_graph(Q->G); Q->G=NULL;
    return 0;

  case QUERY_INIT:
    Q->G=(Q->param[0]==1? String2Graph : Path2Graph)(Q->sparam,2); // remplit Q->G à partir du fichier ou du texte
    if(Q->G->f>0){ // si c'est une famille, on sélectionne le premier graphe
      graph* G=GraphCopy(Q->G->G[0]); // copie le premier graphe
      free_graph(Q->G); // libère complètement la famille Q->G
      Q->G=G; // Q->G=premier graphe
    }
    if(!Q->G->sym) Q->directed=true; // si le graphe est asymétrique
    RET_n(Q->G->n);

  case QUERY_ADJ:
    // pour avoir du min{deg(i),deg(j)} en non orienté
    if((!Q->directed)&&(Q->G->d[Q->i]>Q->G->d[Q->j])) Q->a=GraphHasArc(Q->G,Q->j,Q->i);
    else Q->a=GraphHasArc(Q->G,Q->i,Q->j);
    return 0;

  }

  return 1;
}
