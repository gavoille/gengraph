#ifndef GENGRAPH_FORMATS_COLOR_H
#define GENGRAPH_FORMATS_COLOR_H


#include <gengraph/query.h>


// Valeurs pour COLOR.vColor
enum {
  VCOLOR_NONE,
  VCOLOR_DEG,
  VCOLOR_DEGR,
  VCOLOR_DEGM,
  VCOLOR_RANDG,
  VCOLOR_KCOLOR,
};

typedef struct {
  uint8_t r, g, b;
} color;

// Données renvoyées par GetColorData()
typedef struct {
  int nb; // longueur de colors
  color * colors; // couleurs à utiliser
  int * vColIndices; // pour chaque sommet, l'indice de sa couleur dans colors
} color_data;

typedef struct {
  char const * const chars; // lettres des couleurs
  color const rgb[26]; // palette par défaut
  char const * pal; // palette définie avec -vcolor pal
  int vColor; // mode défini par -vcolor (vaut l'une des constantes ci-dessus)
  int k; // paramètre de -vcolor kcolor
  bool list; // si -vcolor list
} color_settings;

extern color_settings COLOR;


color_data GetColorData(query * Q, int * d);


#endif
