#ifndef GENGRAPH_ALGOS_ROUTING_SCHEMES_H
#define GENGRAPH_ALGOS_ROUTING_SCHEMES_H


#include "exploration.h"


typedef struct query query;


// scénario pour l'option "-check routing"
typedef struct {
  int mode,u,v,dist;
  double stretch;
  int variant,hash;
} routing_scenario;

extern routing_scenario RS_SCENARIO;


/* type pour une fonction f(u,v,T) renvoyant la longueur d'une route
   de u vers v étant donné la table de routage globale T */
typedef int (*rt_length)(int, int, void*);


// structure de données pour la table de routage d'un sommet
typedef struct {
  int n;      // taille des listes
  int *node;  // liste de sommets
  int *dist;  // distances
  int radius; // rayon d'une boule
  int vpd;    // voisin par défaut
} table;


// tables de routage globales pour rs_cluster()
typedef struct {
  int n; // pour libérer les n tables
  table **B; // les boules
  table **S; // les spanning trees depuis les landmarks
  table **R; // les sommets en charge des landmarks
  table **W; // tables des voisins dans le cluster
  int *H; // hashs des sommets
  int *C; // pour routage vers voisins de couleur i
  int center; // centre du cluster (pour RS_SCENARIO.variant=1)
} rs_cluster_tables;


// tables de routage globales pour rs_dcr()

typedef struct { // structure "boule-contiguë" spécifique au schéma AGMNT
  int d;    // distance entre u et v
  int v;    // sommet v=CONT[u][i]
  int s;    // landmark, <0 pour dire via boule-contiguë
  int w;    // nca entre u et v (si via landmark)
} contigue;

typedef struct {
  table **B; // B[u]=tables de voisinage indexées par les sommets
  table **W; // W[u]=tables des représentants indexées par les couleurs
  param_bfs **S; // S[u]=bfs(u) pour u landmark (sinon =NULL)
  int *H; // H[u]=hash du sommet u
  int *C; // C[u]=couleur du sommet u
  int **dist; // distances partielles (issues des landmarks)
  int n; // pour libérer les n tables
  // pour AGMNT (=NULL sinon)
  contigue **CONT;
  int *F; // F[C[u]]=|CONT[u]|=#sommets de hash C[u]
} rs_dcr_tables;


// tables de routage pour rs_tzrplg()
typedef struct {
  table **B; // boules
  table **L; // landmarks
  int* label; // les étiquettes des sommets
  int n; // pour libérer les n tables
} rs_tzrplg_tables;


// tables de routage pour rs_bc()
typedef struct {
  int nbfs; // taille de L
  param_bfs **L; // liste des BFS;
  param_bfs **Lu; // liste des BFS indexé par les sommets
  int **dist; // distances partielles (issues des landmarks)
} rs_bc_tables;


// tables de routage pour rs_hdlbr()
typedef struct {
  table **B; // boules
  table **L; // landmarks
  int* Core; // liste des landmarks
  int* H;    // hash des sommets
  int n;     // pour libérer les n tables
  int core_size;
} rs_hdlbr_tables;


// pour RS_SCENARIO.mode
enum {
  SC_NONE,
  SC_ALL,
  SC_ONE,
  SC_NPAIRS,
  SC_PAIR,
  SC_EDGES,
  SC_UV,
  SC_UNTIL,
};

// Codes pour les fonctions de hachage (-check routing hash)
enum {
  H_PRIME,
  H_SHUFFLE,
  H_MIX,
  H_MOD,
};


void RS_Start(cstring nom, cstring type, graph *G, query const *Q);

void free_rs_cluster_tables(rs_cluster_tables *X);
void free_rs_dcr_tables(rs_dcr_tables *X);
void free_rs_tzrplg_tables(rs_tzrplg_tables *X);
void free_rs_bc_tables(rs_bc_tables *X);
void free_rs_hdlbr_tables(rs_hdlbr_tables *X);

void PrintDistribution(int const* Z, int n, int r, cstring message);

rs_cluster_tables *rs_cluster(graph const* G, int k);
int rs_cluster_length(int u, int v, void *X);

rs_dcr_tables *rs_dcr(graph const* G, int k);
int rs_dcr_length(int u, int v, void *X);

int rs_agmnt_length(int u, int v, void *X);

rs_tzrplg_tables *rs_tzrplg(graph const* G, double t);
int rs_tzrplg_length(int u, int v, void *X);

rs_bc_tables *rs_bc(graph* G, int k);
int rs_bc_length(int u, int v, void *X);

rs_hdlbr_tables *rs_hdlbr(graph const* G, int k);
int rs_hdlbr_length(int u, int v, void *X);

int routing_test(graph* G, void* T, rt_length length, int hmax, int** distp);


#endif
