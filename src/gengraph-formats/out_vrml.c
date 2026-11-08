#include "out.h"
#include "color.h"
#include <gengraph/xy.h>


void OutVrmlInit(HM_OStream * stream, query * Q, int d[Q->n])
{
  if (Q->xy == NULL) {
    FatalError(GGERR_NOT_GEOMETRIC_GRAPH, "-format vrml");
  }

  hm_printf(stream, "#VRML V2.0 utf8\n");
  hm_printf(stream, "Transform {\n");
  hm_printf(stream, "  children [\n");

  // Couleurs des sommets
  color_data colData = {}; // initialisation sécurisée
  if (d != NULL) {
    colData = GetColorData(Q, d);
  }
  color defaultColor = {255, 255, 255};

  for (int i = 0; i < Q->n; ++i) {
    double x = Q->xy->pos[i].x;
    double y = Q->xy->pos[i].y;
    double z = Q->xy->pos[i].z;

    color c = defaultColor;
    if (colData.nb > 0) {
      c = colData.colors[colData.vColIndices[i]];
    }

    hm_printf(stream, "    Transform {\n");
    hm_printf(stream, "      translation %.6f %.6f %.6f\n", x, y, z);
    hm_printf(stream, "      children [\n");
    hm_printf(stream, "        Shape {\n");
    hm_printf(stream, "          geometry Sphere { radius 0.02 }\n");
    hm_printf(stream, "          appearance Appearance {\n");
    hm_printf(stream, "            material Material { diffuseColor %.3f %.3f %.3f }\n",
      c.r / 255.0, c.g / 255.0, c.b / 255.0);
    hm_printf(stream, "          }\n");
    hm_printf(stream, "        }\n");
    hm_printf(stream, "      ]\n");
    hm_printf(stream, "    }\n");
  }

  if (colData.nb > 0) {
    free(colData.colors);
    free(colData.vColIndices);
  }

  // Début de l'IndexedLineSet pour les arêtes
  hm_printf(stream, "    Shape {\n");
  hm_printf(stream, "      geometry IndexedLineSet {\n");
  hm_printf(stream, "        coord Coordinate {\n");
  hm_printf(stream, "          point [\n");
  for (int i = 0; i < Q->n; ++i) {
    hm_printf(stream, "            %.6f %.6f %.6f,\n",
      Q->xy->pos[i].x, Q->xy->pos[i].y, Q->xy->pos[i].z);
  }
  hm_printf(stream, "          ]\n");
  hm_printf(stream, "        }\n");
  hm_printf(stream, "        coordIndex [\n");
}


void OutVrmlEdges(HM_OStream * stream, query * Q)
{
  query_edge_data qe_data = {};
  QueryReinit(Q, &qe_data);
  while (QueryEdge(Q, &qe_data)) {
    hm_printf(stream, "          %d, %d, -1,\n", Q->i, Q->j);
  }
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
