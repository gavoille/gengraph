#include "out.h"
#include "format.h"
#include "color.h"
#include <gengraph/xy.h>


void OutVrmlInit(HM_OStream * stream, query * Q, int d[Q->n])
{
  if (Q->xy == NULL) {
    FatalError(GGERR_NOT_GEOMETRIC_GRAPH, "-format vrml");
  }

  OUT.vSize = .1 * VIEW.vSize;

  hm_printf(stream, "#VRML V2.0 utf8\n");

  if (FORMAT.header) {
    Header(stream, Q, "#", d);
  }

  hm_printf(stream, "Transform {\n");
  hm_printf(stream, "  children [\n");

  struct vsize_deg_info sizeInfo;
  if (FORMAT.vSize == 1 && Q->n > 0) { // taille en fonction du degré
    sizeInfo = GetInfoForDegVSize(Q->n, d);
  }

  color_data colData = {};
  if (d != NULL) {
    colData = GetColorData(Q, d);
  }
  color defaultColor = { 255, 255, 255 };

  double const labelShift = sqrt(OUT.vSize * OUT.vSize / 2.);

  for (int i = 0; i < Q->n; ++i) {
    double x = Q->xy->pos[i].x;
    double y = Q->xy->pos[i].y;
    double z = Q->xy->pos[i].z;

    color c = defaultColor;
    if (colData.nb > 0) {
      c = colData.colors[colData.vColIndices[i]];
    }

    hm_printf(stream, "    Transform {\n");
    hm_printf(stream, "      translation %lf %lf %lf\n", x, y, z);
    hm_printf(stream, "      children [\n");
    hm_printf(stream, "        Shape {\n");
    if (FORMAT.vSize == 1) {
      double sz = sizeInfo.minSize + sizeInfo.stepSize * (d[i] - sizeInfo.minDeg);
      hm_printf(stream, "          geometry Sphere { radius %lf }\n", OUT.vSize * sz);
    } else {
      hm_printf(stream, "          geometry Sphere { radius %lf }\n", OUT.vSize);
    }
    hm_printf(stream, "          appearance Appearance {\n");
    hm_printf(stream, "            material Material { diffuseColor %.3f %.3f %.3f }\n", c.r / 255., c.g / 255., c.b / 255.);
    hm_printf(stream, "          }\n");
    hm_printf(stream, "        }\n");
    hm_printf(stream, "      ]\n");
    hm_printf(stream, "    }\n");
    if (FORMAT.label.type != 0) {
      hm_printf(stream, "    Transform {\n");
      hm_printf(stream, "      translation %lf %lf %lf\n", x + labelShift, y + labelShift, z);
      hm_printf(stream, "      children [\n");
      hm_printf(stream, "        Shape {\n");
      hm_printf(stream, "          geometry Text { string \"%s\", fontStyle FontStyle { size %lf } }\n",
        QueryName(Q, i), OUT.vSize);
      hm_printf(stream, "        }\n");
      hm_printf(stream, "      ]\n");
      hm_printf(stream, "    }\n");
    }
  }

  if (colData.nb > 0) {
    free(colData.colors);
    free(colData.vColIndices);
  }

  hm_printf(stream, "    Shape {\n");
  hm_printf(stream, "      geometry IndexedLineSet {\n");
  hm_printf(stream, "        coord Coordinate {\n");
  hm_printf(stream, "          point [\n");
  for (int i = 0; i < Q->n; ++i) {
    hm_printf(stream, "            %.6f %.6f %.6f,\n", Q->xy->pos[i].x, Q->xy->pos[i].y, Q->xy->pos[i].z);
  }
  hm_printf(stream, "          ]\n");
  hm_printf(stream, "        }\n");
  hm_printf(stream, "        coordIndex [\n");
}


void OutVrmlEnd(HM_OStream * stream, query * Q, int d[Q->n])
{
  (void)Q; (void)d;
  hm_printf(stream, "        ]\n");
  hm_printf(stream, "      }\n");
  hm_printf(stream, "    }\n");
  hm_printf(stream, "  ]\n");
  hm_printf(stream, "}\n");
}
