#ifndef GENGRAPH_GRAPH_CONV_H
#define GENGRAPH_GRAPH_CONV_H


#include "graph.h"


// token pour le type "gdesc_t"
enum {
  // fondamentaux
  T_NODE,  // u : item est un sommet u
  T_EDGE,  // -v : item est un sommet v connecté au précédent de la liste par une arête
  T_ARC,   // ->v : item est un sommet v connecté au précédent de la liste par un arc

  // sucres
  T_OPENE, // -(v ... : item est le premier sommet v d'un groupe d'arêtes
  T_OPENA, // ->(v ... : item est le premier sommet v d'un groupe d'arcs
  T_UNIV,  // -* : le sommet précédent est universel u-(0 ... n-1) sauf u-u
  T_UNOUT, // ->* : le sommet précédent est universel u->(0 ... n-1) sauf u->u
  T_UNIN,  // *->u : item est un sommet universel u<-(0 ... n-1)

  // pour les groupes
  T_ID,    // [i] : item est l'identifiant d'un nouveau graphe d'une famille
  T_NB,    // item est le nombre de graphes de la famille (doit toujours être en tête de liste)
};

// liste chaînée décrivant un graphe ou un groupe de graphes, conçue pour correspondre au format standard
typedef struct gdesc_t gdesc_t;
struct gdesc_t {
  int item, type;
  gdesc_t *next;
};


inline gdesc_t * * GDesc_Insert(gdesc_t * * l, int v, int t)
/*
  Écrit (v,t) dans *l, en utilisant la valeur initiale de *l pour ->next,
  et renvoie un pointeur sur le nouvel élément ->next.
*/
{
  NALLOC(gdesc_t, elem, 1);
  *elem = (gdesc_t){ .item = v, .type = t, .next = *l };
  *l = elem;
  return &elem->next;
}


graph* Matrix2Graph(int n, bool (*M)[n]);
graph* Edges2Graph(int nbNodes, int nbEdges, couple const* edges);
couple* Graph2Edges(graph* G);

graph* List2Graph(gdesc_t* L, int code);
graph* List2Family(gdesc_t *L, int code);

gdesc_t *File2List(FILE *f, int *range);
graph* Path2Graph(cstring path, int code);
graph* String2Graph(cstring str, int code);

graph* Graph2Family(graph* G);


#endif
