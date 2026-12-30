#ifndef GENGRAPH_ALGOS_ALGOS_H
#define GENGRAPH_ALGOS_ALGOS_H


#include "../common.h"

#include <pcg_variants.h>


typedef struct graph graph;
typedef struct query query;

// Drapeaux pour ExtractSubgraph()
enum {
  GRAPH_EXCLUSIVE = 1, // supprimer les sommets donnés plutôt que les sommets non donnés
  GRAPH_KEEP_TABLE = 2, // enregistrer dans pint1 l'association des sommets
};

// Informations fournies par GraphMainInfo()
typedef struct {
  int nbLoops, nbMulti, // nombre de boucles et de multi-arcs
    nbArcs, nbAsym; // nombre d'arcs (tout compris) et d'adjacences sans symétrique
  int nbNegIds, nbOverIds; // nombre de voisins d'ID < 0 et ≥ n
  bool simpleUndir; // graphe simple et non orienté
  int degMax, degMin, nbIsol; // degré maximum, degré minimum et nombre de sommets isolés
} graph_info;

// Structures renvoyées par GetGraphStretch()
typedef struct {
  int u, v;
  double t, d, s;
  int * T; // T[0..]=chemin (se termine par -1)
} stretch_info;

typedef struct {
  stretch_info max, min; // max=stretch_max, min=stretch_max min
} stretch_info_pair;

// Structure renvoyée par RootOfLineGraph
typedef struct {
  graph * G; // le graphe racine
  int * * assoc; // pour chaque arête, le numéro du sommet d'origine correspondant
} root_graph;

// Structures renvoyées par TransposedGraph
typedef struct {
  int i, a; // numéro du sommet, position de l'arête dans la liste de ses voisins
} edge_pos;

typedef struct {
  int * d; // degrés du graphe transposé
  edge_pos * * L; // arêtes avec référence vers l'arête dans le graphe d'origine
} transposed_info;


// ops.c
void SortGraph(graph * G);

void RemoveVertex(graph* G, int u);

void HalfGraph(graph* G, int code);
void MakeGraphSym(graph * G);
transposed_info TransposedGraph(graph const * G);

graph * ExtractSubgraph(graph const * G, int const T[], int k, int flags);

int * GreedyColor(graph* G, int* R);
graph * GraphOfColor(graph const* G, int* col, int k);

// ops_linegraph.c
root_graph RootOfLineGraph(graph const * lineG, bool checkIsLineGraph);


// predicates.c
bool IsSameGraph(query * Q1, query * Q2);
int * Isomorphism(graph* G, graph* H);
graph * Subgraph(graph* G, graph* H);
int * Minor(graph* H, graph* G);
int * InducedSubgraph(graph* H, graph* G);
int GraphArcsFromTo(graph const * G, int u, int v);
bool GraphIsSimple(graph const * G);
bool IsClique(graph const * G, int subVLen, int subV[restrict subVLen]);
bool IsReversedEliminationOrder(graph const * G, int * order);


// props.c
graph_info GraphMainInfo(graph* G);

int * CountDegs(query * Q);
int * CountOutDegs(query * Q);

long CountEdges(graph* G);
long CountQueryEdges(query * Q);
int ExtremeDegree(graph const* G, bool wantsMax);

int Treewidth(graph* H, bool exact);
int *Prune(graph const* G, int *z, bool threshold);
int *PruneQuery(query *Q, int *z, bool threshold);

int* kColor(graph* G, int k);

int * GetGraphVolm(graph* G);

stretch_info_pair GetGraphStretch(graph const* G);

int Hyperbolicity(graph const* G);

// props_clique.c
void MaximalCliques(graph * G, void (* callback)(void * arg, int Rz, int const * R), void * callbackArg);
int * MaximumClique(graph const * G);


// sat.c
void kColorSat(HM_OStream * out, graph* G, int k);
void kIndepSat(HM_OStream * out, graph* G, int k);


// flow.c
double * * MaxFlow(graph const * G, int s, int t);


#endif
