#include "out.h"
#include "format.h"
#include <gengraph/xy.h>
#include <gengraph/algos/algos.h>


static void PrintGmlEscapedStr(HM_OutputStream * stream, char const * str)
{
  for (char const * c = str; *c != '\0'; ++c) {
    if (*c == '&') {
      hm_printf(stream, "&amp;");
    } else if (*c == '"') {
      hm_printf(stream, "&quot;");
    } else {
      hm_printf(stream, "%c", *c);
    }
  }
}


void OutGmlInit(HM_OutputStream * stream, query * Q, int d[Q->n])
/* Début de la sortie du format GML. */
{
  if (FORMAT.header) {
    Header(stream, Q, "#", d);
    hm_printf(stream, "Creator \"GenGraph\"\n");
  }

  hm_printf(stream, "graph [\n");
  if (Q->directed) {
    hm_printf(stream, "  directed 1\n");
  }
  double xScale, yScale;
  ComputePixelsScales(Q, &xScale, &yScale);

  OUT.vSize = 30. * VIEW.vSize;
  struct vsize_deg_info sizeInfo;
  if (FORMAT.vSize == 1) { // taille en fonction du degré
    sizeInfo = GetInfoForDegVSize(Q->n, d);
  }

  for (int i = 0; i < Q->n; ++i) {
    hm_printf(stream, "  node [\n");
    hm_printf(stream, "    id %d\n", i);
    if (FORMAT.label.type != 0) {
      hm_printf(stream, "    label \"");
      PrintGmlEscapedStr(stream, QueryName(Q, i));
      hm_printf(stream, "\"\n");
    }
    bool hasGraphics = (Q->xy != NULL && Q->xy->pos != NULL) || FORMAT.vSize == 1 || VIEW.vSize != 1.;
    if (hasGraphics) {
      hm_printf(stream, "    graphics [\n");
    }
    if (Q->xy != NULL && Q->xy->pos != NULL) {
      hm_printf(stream, "      x %.3lf\n", Q->xy->pos[i].x * xScale);
      hm_printf(stream, "      y %.3lf\n", Q->xy->pos[i].y * yScale);
    }
    if (FORMAT.vSize == 1) {
      double sz = sizeInfo.minSize + sizeInfo.stepSize * (d[i] - sizeInfo.minDeg);
      hm_printf(stream, "      w %.3lf\n", sz);
      hm_printf(stream, "      h %.3lf\n", sz);
    } else if (VIEW.vSize != 1.) {
      hm_printf(stream, "      w %.3lf\n", OUT.vSize);
      hm_printf(stream, "      h %.3lf\n", OUT.vSize);
    }
    if (hasGraphics) {
      hm_printf(stream, "    ]\n");
    }
    hm_printf(stream, "  ]\n");
  }
}


void OutGmlEnd(HM_OutputStream * stream, query * Q, int d[Q->n])
/* Fin de la sortie du format GML. */
{ (void)d; hm_printf(stream, "]\n"); }
