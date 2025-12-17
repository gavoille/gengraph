#include "internal.h"
#include <gengraph/xy.h>
#include <gengraph/algos/algos.h>


static void PrintGmlEscapedStr(FILE * file, char const * str)
{
  for (char const * c = str; *c != '\0'; ++c) {
    if (*c == '&') {
      fprintf(file, "&amp;");
    } else if (*c == '"') {
      fprintf(file, "&quot;");
    } else {
      fprintf(file, "%c", *c);
    }
  }
}


void OutGmlInit(FILE * file, query * Q)
/* Début de la sortie du format GML. */
{
  if (FORMAT.header) {
    Header(file, Q, HEADER_BASE, "#", NULL);
    fprintf(file, "Creator \"GenGraph\"\n");
  }

  fprintf(file, "graph [\n");
  if (Q->directed) {
    fprintf(file, "  directed 1\n");
  }
  double xScale, yScale;
  ComputePixelsScales(Q, &xScale, &yScale);

  OUT.vSize = 30. * VIEW.vSize;
  struct vsize_deg_info sizeInfo;
  int * d = NULL;
  if (FORMAT.vSize == 1 && Q->n > 0) { // taille en fonction du degré
    d = CountDegs(Q);
    sizeInfo = GetInfoForDegVSize(Q->n, d);
  }

  for (int i = 0; i < Q->n; ++i) {
    fprintf(file, "  node [\n");
    fprintf(file, "    id %d\n", i);
    if (FORMAT.label.type != 0) {
      fprintf(file, "    label \"");
      PrintGmlEscapedStr(file, QueryName(Q, i));
      fprintf(file, "\"\n");
    }
    bool hasGraphics = (Q->xy != NULL && Q->xy->pos != NULL) || FORMAT.vSize == 1 || VIEW.vSize != 1.;
    if (hasGraphics) {
      fprintf(file, "    graphics [\n");
    }
    if (Q->xy != NULL && Q->xy->pos != NULL) {
      fprintf(file, "      x %.3lf\n", Q->xy->pos[i].x * xScale);
      fprintf(file, "      y %.3lf\n", Q->xy->pos[i].y * yScale);
    }
    if (FORMAT.vSize == 1) {
      double sz = sizeInfo.minSize + sizeInfo.stepSize * (d[i] - sizeInfo.minDeg);
      fprintf(file, "      w %.3lf\n", sz);
      fprintf(file, "      h %.3lf\n", sz);
    } else if (VIEW.vSize != 1.) {
      fprintf(file, "      w %.3lf\n", OUT.vSize);
      fprintf(file, "      h %.3lf\n", OUT.vSize);
    }
    if (hasGraphics) {
      fprintf(file, "    ]\n");
    }
    fprintf(file, "  ]\n");
  }

  free(d);
}


void OutGmlEnd(FILE * file, query * Q, int * d)
/* Fin de la sortie du format GML. */
{
  fprintf(file, "]\n");
  if (FORMAT.header) {
    Header(file, Q, HEADER_EDGES, "#", d);
  }
}
