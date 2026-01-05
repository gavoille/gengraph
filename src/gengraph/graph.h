#ifndef GENGRAPH_GRAPH_H
#define GENGRAPH_GRAPH_H


#include "common.h"


typedef struct point point;
typedef struct { int u, v; double w; } edge; // une arête avec un poids
typedef struct { int i, j; } couple; // un couple d'indices
typedef struct { int x, y; long z; } triplet; // un triplet d'entiers (avec un long)


// Graphe
typedef struct graph {
  int n;      // nb de sommets, <0 si non défini
  long m;     // nb d'arêtes (calculé à quelques endroits), <0 si non défini ;
              // le type long devrait être utilisé partout pour les nombres d'arêtes
  int *d;     // d[u]=degré du sommet u
  int **L;    // L[u][i]=i-ème voisin du sommet u, i=0...d[u]-1
  bool sort;  // vrai ssi les listes d'adjacence sont triées
  bool sym;   // vrai ssi les listes d'adjacence du graphe sont symétriques (voir GraphMainInfo())
  double **W; // W[u][i]=poids du i-ème voisin du sommet u, i=0...d[u]-1
  point *pos; // tableau de positions des sommets (graphe géométrique)

  // les champs suivants sont utilisés pour communiquer des valeurs
  // ou des résultats à travers les appels de fonctions

  int int1;   // paramètre : entier
  int* pint1; // paramètre : tableau d'entiers
} graph;


graph* new_graph(int n);
graph* new_subgraph(graph const* G);
graph* new_fullgraph(int n);
graph* clone_graph(graph const* G);
void free_graph(graph* G);

/*
  Ajoute un arc ou une arête uv au graphe G à la fin des listes de u et de v, en
  supposant qu'il y a assez de place. (Note : la cohérence éventuelle de champs
  comme G->m, G->sort n'est pas conservée.)
*/
inline void AddArc(graph * G, int u, int v)
{ G->L[u][G->d[u]] = v; ++G->d[u]; }
inline void AddEdge(graph * G, int u, int v)
{ AddArc(G, u, v); AddArc(G, v, u); }

inline void DegreesZero(graph * G)
/* Met à zéro tous les degrés d'un graphe. */
{ hm_memset(G->d, 0, G->n); }

long SizeOfGraph(graph const * G);
void GraphRealloc(graph* G, int const* D);


/*
  Pour la génération des poids des arêtes. On pourrait faire un RAND
  dans [a,b]. Si le graphe est géométrique, on pourrait de manière
  générale prendre toutes les façons de générer des points en 2D
  produites par -xy et prendre la norme entre les extrémités des arêtes.
*/
enum {
  IW_FAIL = -1, // échec du calcul des valuations
  IW_DFL,  // par défaut : GEO pour un graphe géométrique, sinon UNW
  IW_UNW,  // graphe valué uniformément
  IW_GEO,  // graphe euclidien
  IW_R01,  // valuations aléatoires dans [0,1]
  IW_RM11, // valuations aléatoires dans [-1,1]
  IW_FILE, // valuations lues dans un fichier
};

int InitWeights(graph * G, int code, char const * filepath);


#endif
