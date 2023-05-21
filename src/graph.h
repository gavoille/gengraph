#ifndef GENGRAPH_GRAPH_H
#define GENGRAPH_GRAPH_H


#include "common.h"


#define DIMAX       64 // dimension maximum pour un graphe (hypercube, pancake...)
#define SURFACEMAX 256 // nombre maximum de coutures d'une surface


/*
  Ajoute une arête uv au graphe G à la fin des listes de u et de v, en
  supposant qu'il y a assez de place. Attention ! seuls les champs
  G->d et G->L sont mis à jour. La cohérence éventuelle de champs comme
  G->m, G->sort n'est pas conservée.
*/
#define ADD_EDGE(G,u,v)         \
  do { ADD_ARC(G,u,v); ADD_ARC(G,v,u); } while(false)

/* Comme ADD_EDGE, mais sans ajouter u à la liste de v. */
#define ADD_ARC(G,u,v)           \
  do { G->L[u][G->d[u]++]=v; } while(false)


/* graphe ou famille de graphes */
typedef struct _graph graph;
struct _graph {
  int id;     // numéro du graphe, utilisé pour les familles de graphes
  int n;      // nb de sommets, <0 si non défini
  int m;      // nb d'arêtes, <0 si non défini
  int *d;     // d[u]=degré du sommet u
  int **L;    // L[u][i]=i-ème voisin du sommet u, i=0...d[u]-1
  int sort;   // vrai ssi les listes d'adjacences sont triées
  int sym;    // vrai ssi les listes d'adjacence du graphe sont symétriques
  double **W; // W[u][i]=poids du i-ème voisin du sommet u, i=0...d[u]-1
  double *xpos,*ypos; // tableau de positions des sommets (graphe géométrique)
  int f;      // nombre de graphes de la famille, =0 si graphe normal
  graph **G;  // G[i]=i-ème graphe de la famille, i=0..f-1

  // les champs suivants sont utilisés pour communiquer des valeurs
  // ou des résultats à travers les appels de fonctions

  int int1;   // paramètre: entier
  int* pint1; // paramètre: tableau d'entiers
};


/* fonction de test sur un graphe */
typedef int test(graph*);


/* chemin simple d'un graphe G */
typedef struct {
  int n;  /* nombre de sommets du chemin */
  int *P; /* liste ordonnée des sommets du chemin */
  int *V; /* V[u]=i si le sommet u de G est le i-ème (i dans [0,G->n[)
             sommet du chemin (V[P[i]]=i), V[u]=-1 si u n'est dans le
             chemin  */
  int **aux; /* tableau auxiliaire utilisé (et géré) par NextPath() */
} path;


/* token pour le type "list" */
enum {
  T_NODE,  // item est un sommet u
  T_EDGE,  // item est un sommet v connecté au précédent de la liste par une arête: u-v
  T_ARC,   // item est un sommet v connecté au précédent de la liste par un arc: u->v
  T_ID,    // item est l'identifiant d'un nouveau graphe d'une famille
  T_NB,    // item est le nombre de graphes de la famille, item toujours en tête de liste
  T_OPENE, // item est le premier sommet v d'un groupe arête: u-(v ...
  T_OPENA, // item est le premier sommet v d'un groupe arc: u->(v ...

  // tokens non encore gérés
  T_UNIV,  // u-* = item est un sommet universel u-(0 ... n)
  T_UNOUT, // u->* item est un sommet universel u->(0 ... n-1)
  T_UNIN,  // *->u item est un sommet universel u<-(0 ... n-1)
};


/* code pour les fonctions de hachage */
enum {
  H_PRIME,
  H_SHUFFLE,
  H_MIX,
  H_MOD,
};


/* code pour les normes et graphes géométriques */
enum {
  NORM_FAIL,  // norme indéterminée
  NORM_L1,    // norme L1
  NORM_L2,    // norme L2
  NORM_LMAX,  // norme Lmax
  NORM_LMIN,  // norme Lmin
  NORM_POLY,  // norme polygonale
  NORM_HYPER, // norme hyperbolique
};


/*
  Codes pour les algorithmes via l'option -check. La variable CHECK
  vaut l'une de ces constantes. Par défaut, CHECK=CHECK_OFF(=0). Si
  CHECK>0, alors le graphe sera stocké en mémoire. Si
  CHECK>1=CHECK_ON, alors en plus l'algorithme spécifique sera
  appliqué au graphe de sortie.
*/
enum {
  CHECK_OFF=0, // valeur par défaut
  CHECK_ON,    // graphe chargé en mémoire
  // liste des algorithmes
  CHECK_BFS,
  CHECK_DFS,
  CHECK_NCC,
  CHECK_BELLMAN,
  CHECK_STRETCH,
  CHECK_DEGENERATE,
  CHECK_PRUNE,
  CHECK_GCOLOR,
  CHECK_DEG,
  CHECK_ISO,
  CHECK_SUB,
  CHECK_ISUB,
  CHECK_MINOR,
  CHECK_TWDEG,
  CHECK_TW,
  CHECK_PS1,
  CHECK_PS1b,
  CHECK_PS1c,
  CHECK_PS1x,
  CHECK_GIRTH,
  CHECK_RADIUS,
  CHECK_BALL,
  CHECK_DIAMETER,
  CHECK_VOLM,
  CHECK_PATHS,
  CHECK_MAINCC,
  CHECK_SUBDIV,
  CHECK_KCOLOR,
  CHECK_KCOLORSAT,
  CHECK_KINDEPSAT,
  CHECK_INFO,
  CHECK_SIMPLIFY,
  CHECK_RS_CLUSTER,
  CHECK_RS_DCR,
  CHECK_RS_AGMNT,
  CHECK_RS_TZRPLG,
  CHECK_RS_BC,
  CHECK_RS_HDLBR,
};


/*
  Codes pour la variable XYtype indiquant le type de
  distribution/génération des points (xpos,ypos) des graphes
  géométriques.
*/
enum {
  XY_FILE,    // points lus à partir d'un fichier
  XY_UNIF,    // points selon une loi uniforme
  XY_PLAW,    // points selon une loi en puissance
  XY_PERM,    // points selon une permutation 𝜋, (i,𝜋(i))
  XY_MESH,    // points sur une grille Xmesh x Ymesh
  XY_CIRCLE,  // points aléatoires sur un cercle de rayon 1
  XY_CYCLE,   // points réguliers sur un cercle de rayon 1
  XY_RPOLY,   // points aléatoire dans un polygone convexe régulier
  XY_DISK,    // points dans le disque unité triés selon l'angle
  XY_HYPER,   // points selon une loi en puissance dans le disque unité
  XY_CONVEX,  // points dans le disque en position convexe
  XY_CONVEX2, // variante de XY_CONVEX
  XY_USER,    // points définis par la fonction d'adjacence
};


typedef struct { double x, y; } point; // un point du plan
typedef struct { int u, v; double w; } edge; // une arête avec un poids
typedef struct { int i, j; } couple; // un couple d'indices
typedef struct { int x, y; long z; } triplet; // un triplet d'entiers (avec un long)


typedef struct {
  int NF;          /* nb de sommets final du graphe (donc après suppression) */
  int *V;          /* étiquette des sommets, en principe V[i]=i */
  int *VF;         /* VF[j] est l'indice i du j-ème sommet non supprimé */
  int *INC;        /* INC[i]=deg(i). Si =0, alors i est un sommet isolé */
} main_graph_props;


graph* new_graph(int n);
void free_graph(graph* G);

long SizeOfGraph(graph const* G);

path *new_path(graph* G, int* L, int k);
void free_path(path* P);

inline void degres_zero(graph* G)
/*
  Met à zéro tous les degrés d'un graphe. C'est très utile pour se
  servir par exemple des macros ADD_EDGE() et ADD_ARC().
*/
{
  memset(G->d,0,G->n*sizeof(int));
}

int nb_edges(graph* G);
int Degree(const graph* G, int max);

void GraphRealloc(graph* G, int const* D);

graph* new_subgraph(graph const* G);
graph* new_fullgraph(int n);

graph* ExtractSubgraph(graph const* G, int const* T, int k, int code);

inline graph* GraphCopy(graph const* H)
/* Renvoie une copie du graphe H */
{
  return ExtractSubgraph(H,NULL,0,0);
}


// Dans graph_conv.c
graph* List2Graph(list* L, int code);
graph* List2Family(list *L, int code);

list *File2List(cstring file);
graph* File2Graph(cstring file, int code);

graph* Graph2Family(graph* G);


// Dans graph_print.c
void PrintGraphList(const graph* const G);
void PrintGraphMatrix(const graph* const G);
void PrintPath(graph const* G, path const* P);
void PrintGraph(graph* G);
void PrintMorphism(string s, int const* P, int n);


// Dans graph_predicates.c
int *Isomorphism(graph* G, graph* H);
graph* Subgraph(graph* G, graph* H);
graph* GraphOfColor(graph const* G, int* col, int k);
int *Minor(graph* H, graph* G);
int *InducedSubgraph(graph* H, graph* G);
int NextPath(graph* G, path* P, int j);
int AdjGraph(graph const* G, int u, int v);

// Dans graph_predicates_conflict.c
int PS1(graph* G, path* P, int version);


// Dans graph_props.c
int Treewidth(graph* H, int code);
int *Prune(graph const* G, int *z, int code);

void kColorSat(graph* G, int k);
void kIndepSat(graph* G, int k);
int* kColor(graph* G, int k);


// Dans graph_ops.c
int *SortGraph(graph* G, int code);
void RemoveVertex(graph* G, int u);
int *GreedyColor(graph* G, int* R);
void HalfGraph(graph* G, int code);


extern main_graph_props GRAPH;


#endif
