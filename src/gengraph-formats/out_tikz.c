#include "internal.h"
#include "color.h"
#include <gengraph/xy.h>


#define NODE_PADDING 1.4


static fixed_str LatexEscape(cstring str)
/* Renvoie str échappée pour le LaTeX. */
{
  fixed_str buf;
  int j = 0;
  for (int i = 0; str[i] != '\0'; ++i) {
    if (strchr("\\{}_^#&$%~", str[i]) != NULL) {
      buf.s[j] = '\\';
      ++j;
    }
    buf.s[j] = str[i];
    ++j;
  }
  buf.s[j] = '\0';
  return buf;
}


static fixed_str TikzScale(query * Q)
/*
  Essaie de calculer une échelle pour un ratio correct entre la taille de
  l'image TikZ et la taille des nœuds.
*/
{
  fixed_str buf = { "" };
  if (VIEW.scale == NULL) {
  } else if (strcmp(VIEW.scale, "auto") == 0) {
    double sideMean = (Q->xy->bbox.xMax - Q->xy->bbox.xMin + Q->xy->bbox.yMax - Q->xy->bbox.yMin) / 2.;
    sprintf(buf.s, "[scale=%.3lf]", 2. * sqrt(Q->n) / max(1., sideMean));
  } else {
    double xScale, yScale;
    int pos = -1;
    sscanf(VIEW.scale, "%lf %n", &xScale, &pos);
    if (pos == strlen(VIEW.scale)) {
      sprintf(buf.s, "[scale=%.3lf]", xScale);
    } else {
      sscanf(VIEW.scale, "%lf ,%lf", &xScale, &yScale);
      sprintf(buf.s, "[xscale=%.3lf,yscale=%.3lf]", xScale, yScale);
    }
  }
  return buf;
}


void OutTikzInit(FILE * file, query * Q)
/*
  Début de la sortie du format LaTeX utilisant TikZ : entête TeX et
  positions des sommets.
*/
{
  if (Q->xy == NULL || Q->xy->pos == NULL) {
    FatalError(GGERR_NOT_GEOMETRIC_GRAPH, "-format tikz");
  }

  if (FORMAT.header) Header(file, Q, HEADER_BASE, "%", NULL);

  OUT.vSize = 4. * VIEW.vSize;

  fprintf(file, "\\documentclass{standalone}\n");
  fprintf(file, "\\usepackage{tikz}\n");
  fprintf(file, "\\usetikzlibrary{graphs}\n");
  fprintf(file, "\\tikzstyle{vertex}=[draw=black,fill=white,circle,inner sep=%.3lfpt,minimum size=%.3lfpt]\n",
    NODE_PADDING, OUT.vSize);
  fprintf(file, "\\tikzstyle{coordinate}=[draw=none,circle,inner sep=%.3lfpt,minimum size=%.3lfpt]\n",
    NODE_PADDING, OUT.vSize);
  fprintf(file, "\\begin{document}\n");
  fprintf(file, "\n");

  fprintf(file, "\\begin{tikzpicture}%s\n", TikzScale(Q).s);

  // pour avoir au minimum un carré [0,1]×[0,1]
  fprintf(file, "  \\tikzset{every node/.style={draw=none}}\n");
  fprintf(file, "  \\node at (0, 0) {};\n");
  fprintf(file, "  \\node at (1, 1) {};\n");
  fprintf(file, "\n");

  fprintf(file, "  \\tikzset{every node/.style={coordinate}}\n");
  for (int i = 0; i < Q->n; ++i) {
    fprintf(file, "  \\node (%d) at (%lf, %lf)", i, Q->xy->pos[i].x, Q->xy->pos[i].y);
    if (FORMAT.label.type == 0 || FORMAT.label.outer) {
      fprintf(file, " {};\n");
    } else {
      fixed_str name = LatexEscape(QueryName(Q, i));
      fprintf(file, " {$%s$};\n", name.s);
    }
  }

  fprintf(file, "\n");
  fprintf(file, "  \\graph {\n");
}


void OutTikzEnd(FILE * file, query * Q, int * d)
/* Fin de la sortie du format LaTeX utilisant TikZ. */
{
  fprintf(file, "  };\n");
  fprintf(file, "\n");

  color_data colData = GetColorData(Q, d);
  struct vsize_deg_info sizeInfo;
  if (FORMAT.vSize == 1 && Q->n > 0) { // taille en fonction du degré
    sizeInfo = GetInfoForDegVSize(Q->n, d);
  }

  // dessin des sommets avec ou sans étiquette à l'intérieur
  fprintf(file, "  \\tikzset{every node/.style={vertex}}\n");
  for (int i = 0; i < Q->n; ++i) {
    fprintf(file, "  \\node ");
    if (colData.nb > 0) {
      color col = colData.colors[colData.vColIndices[i]];
      fprintf(file, "[fill={rgb,255:red,%d;green,%d;blue,%d}] ", col.r, col.g, col.b);
    }
    if (FORMAT.vSize == 1) {
      double sz = sizeInfo.smin + sizeInfo.alpha * (d[i] - sizeInfo.minDeg);
      fprintf(file, "[minimum size=%.3lfpt] ", sz);
    }
    fprintf(file, "at (%d)", i);
    if (FORMAT.label.type == 0 || FORMAT.label.outer) {
      fprintf(file, " {};\n");
    } else {
      fixed_str name = LatexEscape(QueryName(Q, i));
      fprintf(file, " {$%s$};\n", name.s);
    }
  }

  // dessin des étiquettes extérieures
  if (FORMAT.label.type != 0 && FORMAT.label.outer) {
    fprintf(file, "\n");
    fprintf(file, "\\tikzset{every node/.style={draw=none,minimum size=%.3lfpt}}\n", OUT.vSize);
    for (int i = 0; i < Q->n; ++i) {
      fprintf(file, "  \\node ");
      if (FORMAT.vSize == 1) {
        double sz = sizeInfo.smin + sizeInfo.alpha * (d[i] - sizeInfo.minDeg);
        fprintf(file, "[minimum size=%lfpt] ", sz + NODE_PADDING);
      }
      fixed_str name = LatexEscape(QueryName(Q, i));
      fprintf(file, " at (%d) [above left] {$%s$};\n", i, name.s);
    }
  }

  if (VIEW.caption != NULL) { // légende
    double x = (Q->xy->bbox.xMin + Q->xy->bbox.xMax) / 2.,
      y = Q->xy->bbox.yMax + (Q->xy->bbox.yMax - Q->xy->bbox.yMin) / 10.;
    fixed_str caption = LatexEscape(FormatCaption(Q, VIEW.caption).s);
    fprintf(file, "\n");
    fprintf(file, "\\tikzset{every node/.style={draw=none}}\n");
    fprintf(file, "\\node at (%lf, %lf) {%s};\n", x, y, caption.s);
  }

  fprintf(file, "\\end{tikzpicture}\n");
  fprintf(file, "\n");
  fprintf(file, "\\end{document}\n");

  if (FORMAT.header) Header(file, Q, HEADER_EDGES, "%", d);
}
