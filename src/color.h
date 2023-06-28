#ifndef GENGRAPH_COLOR_H
#define GENGRAPH_COLOR_H


#include "common.h"


typedef struct { uint8_t r, g, b; } color;

typedef struct {
  char paramPal[64]; // mot définissant le dégradé de couleur pour -vcolor pal

  cstring const chars;
  color rgb[26];
  int const nb; // 26
  color *palette;
  int npal;
} graph_color_props;

extern graph_color_props COLOR;


color* GradColor(color const* T, int n, int m);


#endif
