#ifndef GENGRAPH_CLI_SETTINGS_H
#define GENGRAPH_CLI_SETTINGS_H


#include "query_test.h"
#include <gengraph/graph.h>


// Réglages indépendants d'une requête spécifique
typedef struct {
  // format de la sortie
  int format;    // type de la sortie défini par -format
  int vertex0;   // voisinage du sommet à afficher pour -format vertex
  int label;     // -label : affichage des labels des sommets
  bool header;   // -header
  int width;     // -width : nb maximum d'arêtes ou de sommets isolés affichés par ligne
  int shift;     // début de la numérotation des sommets (utilisé en interne par -output-sum)
  int vSize;     // code pour la taille des sommets (actuellement, soit 0 soit 1)
  int vColor;    // code pour la couleur les sommets (union de valeurs VCOLOR_* de format_color.h)

  // informations
  unsigned seed;    // dernière graine du générateur d'aléatoire (soit la première, soit définie avec -seed)
  qprop_t prop;     // propriété définie par -prop
  qtest_t tests[8]; // pile de tests définis par -test
  int curTest;      // indice du dernier test défini

  // pour les graphes géométriques
  bool pos; // vrai ssi -pos
  cstring fileXY; // nom du fichier des coordonnées (pointera sur un élément de argv)
  double boxX, boxY; // pour le redimensionement : <0 signifie pas de redim
  double xMin, yMin, xMax, yMax; // boîte englobante par défaut
  int round; // arrondi de Q->pos.x/y à 10^-ROUND près
  double XYnoiser, XYnoisep; // paramètres pour -xy noise : <0 signifie pas de "noise"
  int XYtype; // type de génération des points, uniforme par défaut
  bool XYunique; // vrai ssi on élimine les points doubles
  int XYgrid; // <>0 si on affiche une grille grisée
  int XYpoly; // nombre de côtés du polygone régulier pour -xy polygon
  double XYratio; // ratio pour les options -xy polar, circle, convex
  bool XYzero; // vrai ssi il faut ajouter le point (0,0) en rouge pour le format dot
  bool XYborder; // vrai ssi il faut ajouter un bord pour le format dot
  int Xmesh, Ymesh; // dimension de la grille pour l'option -xy mesh
  double XYvsize; // facteur d'échelle pour la taille des sommets
  int XYseedk;  // nombre de graînes pour génération des points
  double XYpower; // exposant pour la loi puissance de la génération des points
  double * xSeed, * ySeed; // tableaux de doubles pour les graines
  int XYsurfacesize; // nombre de coutures de la surface pour les graphes géométriques
  int XYsurface[SURFACEMAX]; // signature de la surface

  // aide
  bool htmlHelp; // -html
} settings;

extern settings SETT;


#endif
