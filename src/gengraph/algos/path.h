#ifndef GENGRAPH_ALGOS_PATH_H
#define GENGRAPH_ALGOS_PATH_H


#include "../graph.h"


// Chemin simple d'un graphe G
typedef struct {
  int n;  // nombre de sommets du chemin
  int *P; // liste ordonnée des sommets du chemin
  int *V; /* V[u]=i si le sommet u de G est le i-ème (i dans [0,G->n[)
             sommet du chemin (V[P[i]]=i), V[u]=-1 si u n'est dans le chemin */
  int **aux; // tableau auxiliaire utilisé (et géré) par NextPath()
} path;


#define PS1_LCONF 9  // nb de bits pour coder un sommet dans le graphe des conflits
#define PS1_CONFMAX (1<<PS1_LCONF) // = 2^LCONF = nb max de sommets du graphe des conflits
#define PS1_CONFMASK (PS1_CONFMAX-1) // = CONFMAX-1 = mask pour un sommet
#define PS1_CONFC 2 // constante pour modifier le code des noeuds à 0. Il faut PS1_CONFC>1
#define PS1_NCMAX 512 // taille maximum de la liste de composantes maximales. NCMAX<CONFMAX

// Ensemble de variables pour gérer le graphe des conflits avec PS1
typedef struct conflict {
  int n;   // nb de sommets du graphe d'origine, sert pour la règle 5
  int nbi; // nb de nœuds avec code=-1 (indéterminée)
  int nbzi;// nb de nœuds de code 0 indépendants
  int outmem; // 1 ssi il y a eut un dépassement de CONFMAX ou NCMAX
  int paire[PS1_CONFMAX]; // 1er nœud de la paire xy
  int path[PS1_CONFMAX];  // 1er nœud du chemin P, ne sert que pour PrintConflict()
  int code[PS1_CONFMAX];  // code du nœud i. Valeurs possibles: -1,0,1
  int nbc[PS1_CONFMAX];   // nb de nœuds de la paire i dont le code est <1
  int *comp[PS1_CONFMAX];  // liste des nœuds de la composante de i
  int *cmax[PS1_NCMAX+1]; // liste des composantes maximales
  int tmax[PS1_NCMAX+1]; // taille des composantes maximales
  int ncmax; // taille de la liste cmax
  int nodemax; // noeud correspondant à la composante maximale de la liste cmax
  int valmax; // valeur (VRAI/FAUX) des composantes maximales
  int tcomp[PS1_CONFMAX]; // taille de comp[i]
  int x[PS1_CONFMAX],y[PS1_CONFMAX]; // paire du noeud i, ne sert que pour PrintConflict()
  graph* G; // graphe des conflits
  /* Attention ! les nœuds des listes d'adjacence de G peuvent être >
     CONFMAX et donc aussi > G->n. On s'en sert pour coder un type
     d'arête. Donc si u est un noeud de G et v=G->L[u][i], alors le
     i-ème voisin de u est (v&CONFMASK) et le type de l'arête uv est
     (v>>LCONF). */
} conflict;

// Options pour PS1
typedef struct {
  int version; // entre 0 et 3
  int xDataLen;
  int const * xData; // pour la variante ps1x (version=3)
  conflict * cfl; // si non NULL et version<>0, la structure calculée y est placée, à désallouer avec free_conflict
  bool nestedCall; // si on est dans un appel récursif (laisser à faux)
} ps1_options;


// Propriétés pour la génération d'une chaîne eulérienne pour un graphe non orienté
typedef struct {
  int nbOddDegs; // nombre de sommets de degré impair
  int firstOdd; // premier sommet de degré impair (-1 si aucun)
  long * degCumuls; // cumuls des degrés, de taille G->n+1
} undir_eulerian_props;


path *new_path(graph const* G, int* L, int k);
void free_path(path* P);

int NextPath(graph const* G, path* P, int j);

void PrintPath(graph const* G, path const* P);

undir_eulerian_props GetUndirEulerianProps(graph const * G);
int * EulerianTrailSym(graph * G);


// Dans conflict.c
bool PS1(graph* G, path* P, ps1_options options);
void free_conflict(conflict const* c);


#endif
