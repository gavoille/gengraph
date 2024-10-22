#include "internal.h"
#include <gengraph/xy.h>


void LatexEscape(char buf[], cstring str)
/* Écrit str échappée pour le LaTeX, dans buf. */
{
  int j = 0;
  for (int i = 0; str[i] != '\0'; ++i) {
    if (strchr("\\{}_^#&$%~", str[i]) != NULL) {
      buf[j] = '\\';
      ++j;
    }
    buf[j] = str[i];
    ++j;
  }
  buf[j] = '\0';
}


void OutLatexTkzGraphInit(FILE * file, query * Q)
/*
  Début de la sortie du format LaTeX Tkz-Graph : entête TeX et positions
  des sommets.
*/
{
  if (Q->xy == NULL || Q->xy->pos == NULL) {
    FatalError(GGERR_NOT_GEOMETRIC_GRAPH, "-format latex-tkzgraph");
  }

  if (FORMAT.header) Header(file, Q, HEADER_BASE, "%", NULL);

  fprintf(file, "\\documentclass{standalone}\n");
  fprintf(file, "\\usepackage{tikz}\n");
  fprintf(file, "\\usepackage{tkz-graph}\n");
  fprintf(file, "\\begin{document}\n");
  fprintf(file, "\n");
  fprintf(file, "\\begin{tikzpicture}[scale=10]\n");

  for (int i = 0; i < Q->n; ++i) {
    if (FORMAT.label == 0) {
      fprintf(file, "  \\Vertex[x=%lf, y=%lf]{%d}\n", Q->xy->pos[i].x, Q->xy->pos[i].y, i);
    } else {
      char buf[NAMEMAX * 2];
      LatexEscape(buf, VertexName(Q, i, true));
      fprintf(file, "  \\Vertex[x=%lf, y=%lf, L={%s}]{%d}\n", Q->xy->pos[i].x, Q->xy->pos[i].y, buf, i);
    }
  }

  fprintf(file, "\n");
}


void OutLatexTkzGraphEnd(FILE * file, query * Q, int * d)
/* Fin de la sortie du format LaTeX Tkz-Graph. */
{
  fprintf(file, "\\end{tikzpicture}\n");
  fprintf(file, "\n");
  fprintf(file, "\\end{document}\n");

  if (FORMAT.header) Header(file, Q, HEADER_EDGES, "%", d);
}
