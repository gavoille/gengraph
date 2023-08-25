#ifndef GENGRAPH_FORMAT_COLOR_H
#define GENGRAPH_FORMAT_COLOR_H


#include <gengraph-lib/common.h>


// -vcolor, SETT.vColor
enum {
  VCOLOR_DEG = 1,
  VCOLOR_DEGR = 2,
  VCOLOR_DEGM = VCOLOR_DEG | VCOLOR_DEGR,
  VCOLOR_RANDG = 4,
  VCOLOR_KCOLOR = VCOLOR_DEG | VCOLOR_RANDG,
  VCOLOR_FUNCS = 7, // union des valeurs ci-dessus
  VCOLOR_PAL = 8,
  VCOLOR_LIST = 0x10,
};

typedef struct {
  uint8_t r, g, b;
} color;

typedef struct {
  int nb; // longueur de colors
  color * colors; // couleurs à utiliser
  int * vColIndices; // pour chaque sommet, l'indice de sa couleur dans colors
} color_data;

typedef struct {
  cstring const chars;
  color const rgb[26];

  char paramPal[64]; // paramètre de -vcolor pal
  int paramK; // paramètre de -vcolor kcolor
} color_settings;

extern color_settings COLOR;


color_data GetColorData(void);


#endif
