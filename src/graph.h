#ifndef GENGRAPH_GRAPH_H
#define GENGRAPH_GRAPH_H


#include "common.h"


#define DIMAX       64 // dimension maximum pour un graphe (hypercube, pancake...)
#define SURFACEMAX 256 // nombre maximum de coutures d'une surface


typedef struct { double x, y; } point; // coordonnées 2D
typedef struct { int u, v; double w; } edge; // une arête avec un poids
typedef struct { int i, j; } couple; // un couple d'indices
typedef struct { int x, y; long z; } triplet; // un triplet d'entiers (avec un long)


// graphe ou famille de graphes
/* TODO : en vue de faire de GenGraph une bibliothèque, cette structure
   devrait être la plus légère possible et proposer différentes manières de lire
   le graphe : fonction, listes d'adjacence, matrice d'adjacence, autres données... */
typedef struct graph graph;
struct graph {
  int id;     // numéro du graphe, utilisé dans les familles de graphes ; TODO : déplacer dans query
  int n;      // nb de sommets, <0 si non défini
  int m;      // nb d'arêtes (calculé à quelques endroits), <0 si non défini
  int *d;     // d[u]=degré du sommet u
  int **L;    // L[u][i]=i-ème voisin du sommet u, i=0...d[u]-1
  bool sort;  // vrai ssi les listes d'adjacence sont triées
  bool sym;   // vrai ssi les listes d'adjacence du graphe sont symétriques (voir GraphMainInfo())
  double **W; // W[u][i]=poids du i-ème voisin du sommet u, i=0...d[u]-1
  point *pos; // tableau de positions des sommets (graphe géométrique)

  // pour les familles de graphes
  // TODO : utiliser à la place une structure séparée contenant des requêtes
  int f;      // nombre de graphes de la famille, =0 si graphe normal
  graph **G;  // G[i]=i-ème graphe de la famille, i=0..f-1

  // les champs suivants sont utilisés pour communiquer des valeurs
  // ou des résultats à travers les appels de fonctions

  int int1;   // paramètre : entier
  int* pint1; // paramètre : tableau d'entiers
};


// token pour le type "list"
enum {
  T_NODE,  // item est un sommet u
  T_EDGE,  // item est un sommet v connecté au précédent de la liste par une arête : u-v
  T_ARC,   // item est un sommet v connecté au précédent de la liste par un arc : u->v
  T_ID,    // item est l'identifiant d'un nouveau graphe d'une famille
  T_NB,    // item est le nombre de graphes de la famille, item toujours en tête de liste
  T_OPENE, // item est le premier sommet v d'un groupe arête : u-(v ...
  T_OPENA, // item est le premier sommet v d'un groupe arc : u->(v ...

  /*
  // tokens non encore gérés
  T_UNIV,  // u-* = item est un sommet universel u-(0 ... n)
  T_UNOUT, // u->* item est un sommet universel u->(0 ... n-1)
  T_UNIN,  // *->u item est un sommet universel u<-(0 ... n-1)
  */
};

// liste chaînée décrivant un graphe, utilisée par List2Graph() et cie
typedef struct list list;
struct list {
  int item, type;
  list *next;
};


// informations sur un graphe fournies par GraphMainInfo()
typedef struct {
  int nbLoops, nbMulti, // nombre de boucles et de multi-arcs
    nbEdges, nbAsym; // nombre d'arcs (tout compris) et d'adjacences sans symétrique
  int nbNegIds, nbOverIds; // nombre de voisins d'ID < 0 et ≥ n
  bool simpleUndir; // graphe simple et non orienté
  int degMax, degMin, nbIsol; // degré maximum, degré minimum et nombre de sommets isolés
} graph_info;


graph* new_graph(int n);
graph* new_subgraph(graph const* G);
graph* new_fullgraph(int n);
void free_graph(graph* G);

/*
  Ajoute un arc ou une arête uv au graphe G à la fin des listes de u et de v, en
  supposant qu'il y a assez de place. Attention : seuls les champs
  G->d et G->L sont mis à jour ; la cohérence éventuelle de champs comme
  G->m, G->sort n'est pas conservée.
*/
inline void AddArc(graph * G, int u, int v)
{ G->L[u][G->d[u]++]=v; }

inline void AddEdge(graph * G, int u, int v)
{ AddArc(G,u,v); AddArc(G,v,u); }

long SizeOfGraph(graph const* G);

inline void DegresZero(graph* G)
/* Met à zéro tous les degrés d'un graphe. */
{ memset(G->d,0,G->n*sizeof(*G->d)); }

int CountEdges(graph* G);
int Degree(graph const* G, int max);

void GraphRealloc(graph* G, int const* D);

graph* ExtractSubgraph(graph const* G, int const* T, int k, bool inclusive);

inline graph* GraphCopy(graph const* H)
/* Renvoie une copie du graphe H. */
{
  return ExtractSubgraph(H,NULL,0,false);
}


// Dans graph_ops.c
void SortGraph(graph* G);
void SortGraphIfNeeded(graph* G);

void RemoveVertex(graph* G, int u);
void HalfGraph(graph* G, int code);

int *GreedyColor(graph* G, int* R);
graph* GraphOfColor(graph const* G, int* col, int k);

graph * LineGraph(graph const * rootG);
graph * RootOfLineGraph(graph const * lineG, bool checkIsLineGraph);


// Dans graph_conv.c
graph* Matrix2Graph(int n, bool (*M)[n]);
graph* Edges2Graph(int nbNodes, int nbEdges, couple const* edges);
couple* Graph2Edges(graph* G);

graph* List2Graph(list* L, int code);
graph* List2Family(list *L, int code);

list *File2List(FILE *f, int *range);
graph* Path2Graph(cstring path, int code);
graph* String2Graph(cstring str, int code);

graph* Graph2Family(graph* G);


// Dans graph_print.c
void PrintGraphList(graph const* G);
void PrintGraphMatrix(graph const* G);
void PrintGraph(graph* G);
void PrintMorphism(cstring s, int const* P, int n);


// Dans graph_predicates.c
int *Isomorphism(graph* G, graph* H);
graph* Subgraph(graph* G, graph* H);
int *Minor(graph* H, graph* G);
int *InducedSubgraph(graph* H, graph* G);
bool GraphHasArc(graph const* G, int u, int v);
bool IsClique(graph const* G, int subV[], int subVLen);


// Dans graph_props.c
graph_info GraphMainInfo(graph* G);

int Treewidth(graph* H, int code);
int *Prune(graph const* G, int *z, int code);

void kColorSat(graph* G, int k);
void kIndepSat(graph* G, int k);
int* kColor(graph* G, int k);


#endif
