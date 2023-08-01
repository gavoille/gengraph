#ifndef GENGRAPH_COLOR_H
#define GENGRAPH_COLOR_H


#include "common.h"


typedef struct {
  uint8_t r, g, b;
} color;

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
  char paramPal[64]; // mot définissant le dégradé de couleurs pour -vcolor pal
  int paramK; // paramètre de -vcolor kcolor

  cstring const chars;
  color rgb[26];
  int const nb; // 26 (taille de rgb)
  color * palette;
  int npal; // taille de la palette
} graph_color_props;

extern graph_color_props COLOR;


color* GradColor(color const* T, int n, int m);


#endif
