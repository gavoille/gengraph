#ifndef GENGRAPH_GRAPH_CONV_H
#define GENGRAPH_GRAPH_CONV_H


#include "graph.h"


// drapeaux modifiant le comportement des fonctions de chargement de graphe
enum {
  GCONV_SORT_LISTS = 1,          // trier les listes d'adjacence du résultat
  GCONV_AUTO_SHIFT = 2,          // décaler automatiquement des numéros de sommet s'il n'y a pas de sommet 0
  GCONV_USE_GLOBAL_SUBGRAPH = 4, // utiliser le sous-graphe défini par GRAPH.V et GRAPH.NF
  GCONV_SORT_IDS = 8,            // trier les identifiants du groupe de graphes
  GCONV_DONT_FREE = 0x10,        // ne pas libérer la liste à la fin
  GCONV_SINGLE_GRAPH = 0x20,     // premier graphe seulement
};


// groupe de graphes avec identifiant (pour -filter et load+)
typedef struct {
  int n;
  struct {
    int id;
    graph * G;
  } * g;
} graph_group;


// soit un graphe seul, soit un groupe
typedef union {
  graph * G;
  graph_group GG;
} graph_or_group_t;


// token pour le type gdesc_t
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
  T_ID,    // [i] : item est l'identifiant d'un nouveau graphe d'un groupe
  T_NB,    // (en tête de description) item est le nombre de graphes du groupe
};

// liste chaînée décrivant un graphe ou un groupe de graphes, conçue pour correspondre au format standard
typedef struct gdesc_t gdesc_t;
struct gdesc_t {
  int item, type;
  gdesc_t *next;
};


graph_group new_graph_group(int n);
void free_graph_group(graph_group GG);

inline gdesc_t * * GDesc_Insert(gdesc_t * * l, int v, int t)
/*
  Écrit (v,t) dans *l, en utilisant la valeur initiale de *l pour ->next.
  Renvoie un pointeur sur le nouvel élément ->next.
*/
{
  NALLOC(gdesc_t, elem, 1);
  *elem = (gdesc_t){ .item = v, .type = t, .next = *l };
  *l = elem;
  return &elem->next;
}

void GDesc_Free(gdesc_t * l);


graph * Matrix2Graph(int n, bool M[n][n]);
graph * Edges2Graph(int nbNodes, int nbEdges, couple const * edges);
couple * Graph2Edges(graph* G);

gdesc_t * File2List(FILE * f, int const * range);
graph * List2Graph(gdesc_t * L, int flags);
graph_or_group_t List2Group(gdesc_t * L, int flags);
graph_or_group_t Path2Group(cstring path, int flags);
graph_or_group_t String2Group(cstring str, int flags);

graph_group Graph2Group(graph * G);


// Dans graph_print.c
void PrintGroup(graph_group GG);


#endif
