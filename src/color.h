#ifndef GENGRAPH_COLOR_H
#define GENGRAPH_COLOR_H


#include "common.h"


typedef struct { unsigned r : 8, g : 8, b : 8; } color;

typedef struct {
  char PARAM_PAL[64]; /* mot définissant le dégradé de couleur pour -vcolor pal */

  cstring const COLOR_CHAR;
  color COLOR_RGB[26];
  int const COLOR_NB;
  color *PALETTE;
  int NPAL;
} graph_color_props;


extern graph_color_props COLOR;


color* GradColor(color const* T, int n, int m);


#endif
