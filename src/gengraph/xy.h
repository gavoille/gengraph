#ifndef GENGRAPH_XY_H
#define GENGRAPH_XY_H


#include "common.h"


#define SURFACE_MAX 256 // nombre maximum de coutures d'une surface


typedef struct graph graph;
typedef struct query query;

typedef struct point { // Coordonnées 2D
  double x, y;
} point;

typedef struct { // Boîte
  double xMin, yMin, xMax, yMax;
} rectangle;

// Paramètres et données spécifiques aux requêtes de graphes géométriques (champ de query)
typedef struct query_xy {
  point * pos; // coordonnées des points (tableau)
  rectangle bbox; // boîte englobante (définie soit par -xy box soit lors du calcul des coordonnées)

  int type; // type de génération des points, uniforme par défaut
  int norm; // type de norme (-norm)
  int normPoly; // nombre de côtés du polygone pour -norm poly
  double normLp; // paramètre réel p>0 pour -norm Lp
  cstring file; // nom du fichier des coordonnées (pointera sur un élément de argv)
  int round; // arrondi de pos.x/y à 10^-ROUND près
  struct { double r, p; } noise; // paramètres pour -xy noise : <0 signifie pas de "noise"
  bool customBox; // vrai ssi -xy box utilisé
  bool unique; // vrai ssi on élimine les points doubles
  int poly; // nombre de côtés du polygone régulier pour -xy polygon
  double ratio; // ratio pour les options -xy polar, circle, convex
  int width; // largeur de la grille avec options -xy mesh-[x|y]
  graph * G; // graphe pour -xy tree
  int vertex; // sommet racine pour -xy tree
  int direction; // direction pour -xy tree (0 : ordonnées, 1 : abscisses)

  double power; // exposant pour la loi puissance de la génération des points (-xy seed ou hyper)
  struct {
    int k; // nombre de graines
    point * pos;
  } seed; // graines (-xy seed)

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

// Codes pour le champ type indiquant le type de distribution/génération des points (pos)
enum {
  XY_NONE,
  XY_UNIF,     // points selon une loi uniforme (par défaut)
  XY_FILE,     // points lus à partir d'un fichier
  XY_SEED,     // points selon une loi en puissance
  XY_PERM,     // points selon une permutation 𝜋, (i,𝜋(i))
  XY_MESH,     // points sur une grille carrée au maximum
  XY_MESH_X,   // points sur une grille avec xy->width colonnes
  XY_MESH_Y,   // points sur une grille avec xy->width lignes
  XY_HEXA_X,   // points sur une grille d'hexagones, xy->width par ligne
  XY_HEXA_Y,   // points sur une grille d'hexagones, xy->width par colonne
  XY_BRICKS_X, // points sur un mur de briques avec xy->width colonnes
  XY_BRICKS_Y, // points sur un mur de briques avec xy->width lignes
  XY_CIRCLE,   // points aléatoires sur un cercle de rayon 1
  XY_CYCLE,    // points réguliers sur un cercle de rayon 1
  XY_RPOLY,    // points aléatoire dans un polygone convexe régulier
  XY_DISK,     // points dans le disque unité triés selon l'angle
  XY_HYPER,    // points selon une loi en puissance dans le disque unité
  XY_CONVEX,   // points dans le disque en position convexe
  XY_CONVEX2,  // variante de XY_CONVEX
  XY_TREE,     // points organisés pour afficher agréablement un arbre
  XY_USER,     // points définis par la fonction d'adjacence

  XY_ADJ_NONE,
  XY_ADJ_RATIO,  // fixer la hauteur de la forme de largeur 1 dans laquelle placer les sommets
  XY_ADJ_BOX,    // changer l'échelle, mettre dans une boîte englobante [0, w] × [0, h]
  XY_ADJ_ROUND,  // fixer une précision à laquelle arrondir
  XY_ADJ_NOISE,  // ajouter du bruit
  XY_ADJ_UNIQUE, // pour chaque ensemble de sommets à la même position, n'en garder qu'un seul
};


query_xy * new_query_xy(void);
query_xy * clone_query_xy(query_xy const * xy, int n);
void free_query_xy(query_xy * xy);

void InitXY(query* Q);


#endif
