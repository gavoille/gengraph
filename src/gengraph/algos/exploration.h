#ifndef GENGRAPH_ALGOS_EXPLORATION_H
#define GENGRAPH_ALGOS_EXPLORATION_H


#include "../common.h"


typedef struct graph graph;


// Structure de données pour le BFS
typedef struct {
  int nroots;// nombre de racines/sources.
  int const *roots;// racines/sources du BFS.
  int root;  // racine s'il n'y en a qu'une seule.
  int radius;// excentricité du sommet source s'il n'y en a qu'un seul.
  int cycle; /* longueur du plus petit cycle passant par la source (s'il
                n'y en a qu'une seule) rencontré lors du parcours. Cette
                valeur (>2) est indépendante du parcours spécifique des
                voisins (i.e. de tout BFS). Elle ne dépend que de la
                structure non étiquetée du graphe et de la source. Si
                cycle<0, alors cette longueur est infinie. On peut
                déterminer la maille du graphe en prenant le minimum
                obtenu pour chacun des sommets du graphe comme
                source. */
  int *D;    /* D[u]=distance entre u et root. Les sommets u avec
                D[u]=-1 sont à une distance infinie de root (situation
                initiale par défaut). En entrée, les sommets avec
                D[u]=-2 sont considérés comme inexistants dans le
                graphe. Si D=NULL, D est alloué puis initialisé à
                -1. */
  int *P;    /* P[u]=père de u dans un arbre BFS de racine root, avec
                P[root]=-1. Seuls les sommets u<>root avec D[u]>=0 ont
                un père défini. Si P=NULL, alors P est alloué. Il
                n'est pas nécessaire de l'initialiser. */
  int *B;    /* B[u]=branche de u, c'est-à-dire le voisin de root qui
                est son ascendant. Nécessaire pour savoir si root est
                dans un cycle. */
  int n;     /* nombre de sommets parcourus = nombre d'éléments dans
                la file */
  int *queue;/* contenu de la file = liste des n sommets parcourus. La
                taille de ce tableau est toujours le nombre de sommets
                du graphe. */
  int clean; /* permet d'initialiser à -1 les sommets parcourus dans
                le précédent bfs(). Par défaut, clean=0, et le tableau
                D n'est pas initialisé (sauf si D=NULL, dans ce cas il
                est initialisé complètement à -1). Si clean=2, alors
                on remet D[u] à -1 seulement pour les sommets u de
                file. C'est plus rapide si bfs() est utilisé plusieurs
                fois avec le même paramètre et tous les sommets ne
                sont pas visités (vmax ou hmax >0). Si clean=1, alors
                on force l'initialisation complète de D à -1, puis on
                passe clean=2 (pour les appels suivants). */
  int tf;    /* tête de file, i.e. nombre d'éléments parcourus dont tous
                les voisins ont été enfilés (tf<=n). */
  int cont;  /* cont=1 si on poursuit le bfs() précédent là où on
                s'était arrêté dans le cas d'un arrêt par hmax. Par
                défaut cont=0. Après le 1er bfs() où cont=1, cont
                passe à 2. Cela sert à augmenter progressivement la
                hauteur jusqu'à obtenir une certaine condition. */
  int vmax;  // arrête le parcours lorsque vmax sommets ont été parcourus
  int hmax;  // arrête le parcours lorsqu'un sommet de hauteur => hmax doit être visité
} param_bfs;

param_bfs *new_param_bfs(void);
void free_param_bfs(param_bfs* X);
param_bfs *bfs2(graph const* G, int nsources, int const sources[nsources], param_bfs* X);

inline param_bfs *bfs(graph const* G, int source, param_bfs* X)
/* Raccourci pour un BFS avec une seule source. */
{ return bfs2(G, 1, &source, X); }


// Structure de données pour le DFS
typedef struct{
  int nroots; // nombre de sources données à la fonction
  int const *roots; // sources données à la fonction
  int nc;  // nc=nombre de composantes connexes du graphe
  int na;  // na=nombre de sommets d'articulation (ou cut-vertex)
  int *C;  // C[u]=couleur de la composante de u, entier de [0,nc[ ou sommet supprimé
  int ncfc;// ncfc=nombre de composantes fortement connexes (pour un graphe orienté)
  int *CFC;// CFC[u]=couleur de la composante fortement connexe de u (pour un graphe orienté)
  int *P;  // P[u]=parent de u dans une forêt couvrante, P[racine]=-1
  int *d;  // d[u]=indice du sommet u dans l'ordre de parcours du DFS, entier de [0,n[ (permutation)
  int *db; // db[u]=date de début de visite du sommet u, entier de [0,n*2[
  int *de; // de[u]=date de fin de visite du sommet u, entier de [0,n*2[
  int *H;  // H[u]=profondeur de u dans l'arborescence, H[racine]=0
  bits_t *A;  // bit(A, u)=vrai ssi u est un sommet d'articulation
} param_dfs;

param_dfs *new_param_dfs(int n);
void free_param_dfs(param_dfs* X);
param_dfs *dfs(graph const* G, int nsources, int const sources[nsources], param_dfs *X);
int * DFSOrder(param_dfs * X, int n);
int * DFSRoots(param_dfs * X, int n);


// Pour Bellman-Ford
typedef struct param_bellman {
  int n;        // nombre de sommets du graphe
  int nsources; // nombre de sources
  int const *sources; // sources
  int source;   // source s'il n'y en a qu'une
  int *parent;  // tableau des parents: parent[u], -1 si pas de père
  double *dist; // tableau de distance: dist[u]

  // variables internes pour BellmanFord()
  int *queue; // file des sommets à traiter
  bits_t *mark; // pour savoir si un sommet est dans la file
  int multiple; // pour appels multiples sur le même graphe (valeurs 0,1,2)
  double wmin; // pour appels multiples, poids minimum > 0
} param_bellman;

param_bellman *new_param_bellman(int n);
void free_param_bellman(param_bellman* p);
param_bellman* BellmanFord2(graph const* G, int nsources, int const sources[nsources], param_bellman *p);

inline param_bellman* BellmanFord(graph const* G, int source, param_bellman *p)
/* Raccourci pour un Bellman-Ford avec une seule source. */
{ return BellmanFord2(G, 1, &source, p); }


int * LexBFS(graph const * G);


// Pour A*
typedef struct param_astar param_astar;
struct param_astar {
  int nsources, ndests; // nombre de sources et de destinations
  int * sources;        // sources
  int * dests;          // destinations
  int goal;             // nombre de destinations à trouver (mettre plus que ndests pour tout explorer)
  double (* heurist)(graph const * G, param_astar * p, int u); // heuristique devant retourner le nouveau coût supposé du sommet i
  void * data;          // données qui peuvent être utilisées par l'heuristique

  // résultats
  int done;             // nombre de destinations atteintes
  int * parent;         // parent de chaque sommet, -1 si pas accédé, u si u est une source
  double * dist;        // distance de chaque sommet, INFINITY si pas trouvé
  int nvv, nve;         // nombre de sommets et d'arêtes visités
};

param_astar * new_param_astar(int n, int source, int dest, double (* heurist)(graph const * G, param_astar * p, int u));
param_astar * new_param_astar2(int n, int nsources, int const sources[nsources], int ndests, int const dests[ndests], int goal,
  double (* heurist)(graph const * G, param_astar * p, int u));
void free_param_astar(param_astar * p);

double heurist_dijkstra(graph const * G, param_astar * p, int u);
double heurist_astar(graph const * G, param_astar * p, int u);

void AStar(graph const * G, param_astar * p);


int * ParentsToPath(int const parents[], int destV);


#endif
