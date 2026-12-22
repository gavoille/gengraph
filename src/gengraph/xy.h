#ifndef GENGRAPH_XY_H
#define GENGRAPH_XY_H


#include "common.h"


#define SURFACE_MAX 256 // nombre maximum de coutures d'une surface
#define XY_DIM_MAX 3 // nombre maximum de dimensions d'un point


typedef struct graph graph;
typedef struct query query;

typedef union point { // Coordonnées 2D ou 3D (z pas toujours utilisé)
  struct {
    double x, y, z;
  };
  double pos[XY_DIM_MAX]; // on peut utiliser indifféremment x, y et z ou bien pos
} point;

#define make_point(...) ((point){ { __VA_ARGS__ } }) // pour construire un point sans doubles accolades

typedef union {
  struct {
    double xMin, yMin, zMin;
    double xMax, yMax, zMax;
  };
  struct {
    double posMin[XY_DIM_MAX];
    double posMax[XY_DIM_MAX];
  };
} rectangle;

// Données d'une commande de positionnement
typedef struct {
  int type;
  struct {
    int * i; size_t iLen;
    double * d; size_t dLen;
    char * * s; size_t sLen;
    query * Q;
  } param;
} query_xy_command;

DeclareDynArr(query_xy_command);

// Paramètres et données spécifiques aux requêtes de graphes géométriques (champ de query)
typedef struct query_xy {
  int dim; // nombre de dimensions utilisées (toujours 2 ou 3)
  point * pos; // coordonnées des points (tableau)
  rectangle bbox; // boîte englobante (définie lors du calcul des coordonnées, éventuellement par -xy-post box)

  query_xy_command xyMain; // commande d'algorithme de positionnement
  DynArr(query_xy_command) xyPre, xyPost; // commandes de pré- et post-traitement

  int norm, normPoly; // type de norme (-norm), et nombre de côtés du polygone pour -norm poly
  double normLp; // paramètre réel p>0 pour -norm Lp
  double ratio; // ratio pour les options -xy unif, circle, convex...
  int round; // nombre de chiffres après la virgule à afficher, correspondant normalement à l'arrondi des positions (à 10^-round)
  bool customBox; // si une boîte englobante personnalisée a été mise en place (avec -xy-post box)
  struct {
    int size; // nombre de coutures de la surface
    int sig[SURFACE_MAX]; // signature de la surface
  } surface;
} query_xy;

// Codes pour les normes ou distances
enum {
  NORM_FAIL,  // norme indéterminée
  NORM_L1,    // norme L1
  NORM_L2,    // norme L2
  NORM_LP,    // norme Lp
  NORM_LMAX,  // norme Lmax
  NORM_LMIN,  // norme Lmin (pseudo-distance)
  NORM_POLY,  // norme polygonale (pseudo-norme)
  NORM_HYPER, // norme hyperbolique (distance)
};

// Codes pour le champ xyMain.type indiquant le type de distribution/génération des points (pos)
enum {
  XY_NONE,
  XY_USER,      // points définis par la méthode INIT de la requête
  XY_UNIF,      // points selon une loi uniforme (par défaut)
  XY_LOAD,      // points lus à partir d'un fichier
  XY_SEED,      // points selon une loi en puissance
  XY_PERM,      // points selon une permutation 𝜋, (i,𝜋(i))
  XY_MESH,      // points sur une grille carrée au maximum
  XY_MESH_X,    // points sur une grille avec nombre de colonnes donné
  XY_MESH_Y,    // points sur une grille avec nombre de lignes donné
  XY_GRID,      // points sur une grille multidimensionnelle
  XY_HYPERCUBE, // comme XY_GRID mais avec le paramètre d'hypercube
  XY_HEXA_X,    // points sur une grille d'hexagones, nombre de colonnes donné
  XY_HEXA_Y,    // points sur une grille d'hexagones, nombre de lignes donné
  XY_BRICKS_X,  // points sur un mur de briques avec nombre de colonnes donné
  XY_BRICKS_Y,  // points sur un mur de briques avec nombre de lignes donné
  XY_CYCLE,     // points réguliers sur un cercle de rayon 1
  XY_CIRCLE,    // points aléatoires sur un cercle de rayon 1
  XY_DISK,      // points dans le disque unité triés selon l'angle
  XY_HYPER,     // points selon une loi en puissance dans le disque unité
  XY_POLYGON,   // points aléatoire dans un polygone convexe régulier
  XY_SURFACE,   // comme XY_POLYGON mais avec une signature de surface
  XY_CONVEX,    // points dans le disque en position convexe
  XY_CONVEX2,   // variante de XY_CONVEX
  XY_BALL,      // points aléatoires uniformément dans la boule unité
  XY_TREE,      // points organisés pour afficher agréablement un arbre
  XY_FUNC,      // coordonnées données par deux fonctions
  XY_FUNC3,     // coordonnées données par trois fonctions
  XY_INHERIT,   // points hérités d'une sous-requête (pour une opération)
};

// Codes pour le champ type des xyPre indiquant le type d'ajustement
enum {
  XY_PRE_RATIO, // fixer la hauteur de la forme de largeur 1 dans laquelle placer les sommets
  XY_PRE_DIM,   // changer le nombre de dimensions
};

// Codes pour le champ type des xyPost indiquant le type d'ajustement
enum {
  XY_POST_BOX,      // changer l'échelle, mettre dans une boîte englobante [0, w] × [0, h]
  XY_POST_BOX3,     // changer l'échelle 3D, mettre dans une boîte englobante [0, w] × [0, h] × [0, d]
  XY_POST_ROUND,    // fixer une précision à laquelle arrondir
  XY_POST_NOISE,    // ajouter du bruit
  XY_POST_UNIQUE,   // tant qu'il y a deux sommets à la même position, recommencer la génération
  XY_POST_APPLY_F,  // appliquer deux fonction aux coordonnées
  XY_POST_APPLY_F3, // appliquer trois fonctions aux coordonnées
};


query_xy * new_query_xy(query * Q);
query_xy * clone_query_xy(query_xy const * xy, int n);
void free_query_xy(query_xy * xy);
query_xy_command clone_query_xy_command(query_xy_command const * xyCmd);
void free_query_xy_command(query_xy_command * xyCmd);

void InitXY(query * Q);
void UserXY(query * Q);


#endif
