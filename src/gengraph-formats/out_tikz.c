#include "out.h"
#include "format.h"
#include "color.h"
#include <gengraph/xy.h>


#define NODE_PADDING 1.4


static fixed_str LatexEscape(char const * str)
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
  Essaie de calculer une échelle pour un ratio correct entre la taille
  de l'image TikZ et la taille des nœuds.
*/
{
  fixed_str buf = { "" };
  if (VIEW.scale == NULL) {
  } else if (strcmp(VIEW.scale, "auto") == 0) {
    double sideMean = (Q->xy->bbox.xMax - Q->xy->bbox.xMin + Q->xy->bbox.yMax - Q->xy->bbox.yMin) / 2.;
    sprintf(buf.s, "[scale=%.3lf]", 2. * sqrt(Q->n) / max(1., sideMean));
  } else {
    double xScale, yScale;
    int nbValues = sscanf(VIEW.scale, "%lf ,%lf", &xScale, &yScale);
    if (nbValues == 1) {
      sprintf(buf.s, "[scale=%.3lf]", xScale);
    } else {
      sprintf(buf.s, "[xscale=%.3lf,yscale=%.3lf]", xScale, yScale);
    }
  }
  return buf;
}


void OutTikzInit(HM_OStream * stream, query * Q, int d[Q->n])
/*
  Début de la sortie du format LaTeX utilisant TikZ : entête TeX et
  positions des sommets.
*/
{
  if (Q->xy == NULL) {
    FatalError(GGERR_NOT_GEOMETRIC_GRAPH, "-format tikz");
  }

  if (FORMAT.header) {
    Header(stream, Q, "%", d);
  }

  OUT.vSize = 4. * VIEW.vSize;

  hm_printf(stream, "\\documentclass{standalone}\n");
  hm_printf(stream, "\\usepackage{tikz}\n");
  hm_printf(stream, "\\usetikzlibrary{graphs%s}\n", FORMAT.eLabel.type != 0 ? ",quotes" : "");
  hm_printf(stream, "\\tikzstyle{vertex}=[draw=black,fill=white,circle,inner sep=%.3lfpt,minimum size=%.3lfpt]\n",
    NODE_PADDING, OUT.vSize);
  hm_printf(stream, "\\tikzstyle{coordinate}=[draw=none,circle,inner sep=%.3lfpt,minimum size=%.3lfpt]\n",
    NODE_PADDING, OUT.vSize);
  hm_printf(stream, "\\begin{document}\n");
  hm_printf(stream, "\n");

  if (FORMAT.eLabel.type == 0) {
    hm_printf(stream, "\\begin{tikzpicture}%s\n", TikzScale(Q).s);
  } else {
    fixed_str scale = TikzScale(Q);
    if (scale.s[0] != '\0') {
      sprintf(scale.s + strlen(scale.s) - 1, ",");
    }
    hm_printf(stream, "\\begin{tikzpicture}[%severy edge quotes/.style={draw=none}]\n", scale.s + 1);
  }

  // pour avoir au minimum un carré [0,1]×[0,1]
  hm_printf(stream, "  \\tikzset{every node/.style={draw=none}}\n");
  hm_printf(stream, "  \\node at (0, 0) {};\n");
  hm_printf(stream, "  \\node at (1, 1) {};\n");
  hm_printf(stream, "\n");

  color_data colData = GetColorData(Q, d);
  struct vsize_deg_info sizeInfo;
  if (FORMAT.vSize == 1 && Q->n > 0) { // taille en fonction du degré
    sizeInfo = GetInfoForDegVSize(Q->n, d);
  }

  // dessin des sommets avec ou sans étiquette à l'intérieur
  hm_printf(stream, "  \\tikzset{every node/.style={vertex}}\n");
  for (int i = 0; i < Q->n; ++i) {
    hm_printf(stream, "  \\node (%d)", i);
    if (colData.nb > 0) {
      color col = colData.colors[colData.vColIndices[i]];
      hm_printf(stream, " [fill={rgb,255:red,%d;green,%d;blue,%d}]", col.r, col.g, col.b);
    }
    if (FORMAT.vSize == 1) {
      double sz = sizeInfo.minSize + sizeInfo.stepSize * (d[i] - sizeInfo.minDeg);
      hm_printf(stream, " [minimum size=%.3lfpt]", sz);
    }
    hm_printf(stream, " at (%.3lf, %.3lf)", Q->xy->pos[i].x, Q->xy->pos[i].y);
    if (FORMAT.label.type == 0 || FORMAT.label.outer) {
      hm_printf(stream, " {};\n");
    } else {
      fixed_str name = LatexEscape(QueryName(Q, i));
      hm_printf(stream, " {$%s$};\n", name.s);
    }
  }

  // dessin des étiquettes extérieures
  if (FORMAT.label.type != 0 && FORMAT.label.outer) {
    hm_printf(stream, "\n");
    hm_printf(stream, "\\tikzset{every node/.style={draw=none,minimum size=%.3lfpt}}\n", OUT.vSize);
    for (int i = 0; i < Q->n; ++i) {
      hm_printf(stream, "  \\node");
      if (FORMAT.vSize == 1) {
        double sz = sizeInfo.minSize + sizeInfo.stepSize * (d[i] - sizeInfo.minDeg);
        hm_printf(stream, " [minimum size=%.3lfpt]", sz + NODE_PADDING);
      }
      fixed_str name = LatexEscape(QueryName(Q, i));
      hm_printf(stream, " at (%d) [above left] {$%s$};\n", i, name.s);
    }
  }

  hm_printf(stream, "\n");
  hm_printf(stream, "  \\graph {\n");
}


void OutTikzEnd(HM_OStream * stream, query * Q, int d[Q->n])
/* Fin de la sortie du format LaTeX utilisant TikZ. */
{
  (void)d;
  hm_printf(stream, "  };\n");

  if (VIEW.caption != NULL) { // légende
    double x = (Q->xy->bbox.xMin + Q->xy->bbox.xMax) / 2.,
      y = Q->xy->bbox.yMax + (Q->xy->bbox.yMax - Q->xy->bbox.yMin) / 10.;
    fixed_str caption = LatexEscape(FormatCaption(Q, VIEW.caption).s);
    hm_printf(stream, "\n");
    hm_printf(stream, "\\tikzset{every node/.style={draw=none}}\n");
    hm_printf(stream, "\\node at (%lf, %lf) {%s};\n", x, y, caption.s);
  }

  hm_printf(stream, "\\end{tikzpicture}\n");
  hm_printf(stream, "\n");
  hm_printf(stream, "\\end{document}\n");
}
