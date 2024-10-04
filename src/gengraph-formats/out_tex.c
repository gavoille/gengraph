#include "internal.h"
#include <gengraph/xy.h>


void OutLatexTkzGraphInit(FILE * file, query * Q)
/*
  Début de la sortie du format LaTeX Tkz-Graph : entête TeX et positions
  des sommets.
*/
{
  if (Q->xy == NULL || Q->xy->pos == NULL) {
    FatalError(GGERR_NOT_GEOMETRIC_GRAPH, "-format tex-tkzgraph");
  }

  fprintf(file, "\\documentclass{standalone}\n");
  fprintf(file, "\\usepackage{tikz}\n");
  fprintf(file, "\\usepackage{tkz-graph}\n");
  fprintf(file, "\\begin{document}\n");
  fprintf(file, "\n");
  fprintf(file, "\\begin{tikzpicture}[scale=10]\n");

  for (int i = 0; i < Q->n; ++i) {
    fprintf(file, "  \\Vertex[x=%f, y=%f]{%d}\n", Q->xy->pos[i].x, Q->xy->pos[i].y, i);
  }
}


void OutLatexTkzGraphEnd(FILE * file, query * Q)
/* Fin de la sortie du format LaTeX Tkz-Graph. */
{
  fprintf(file, "\\end{tikzpicture}\n");
  fprintf(file, "\n");
  fprintf(file, "\\end{document}\n");
}
