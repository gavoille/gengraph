#include "internal.h"
#include <gengraph/xy.h>


void OutGraphmlInit(FILE * file, query * Q)
/* Début de la sortie du format GraphML. */
{
  fprintf(file, "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n");
  if (FORMAT.header) {
    fprintf(file, "<!--\n");
    Header(file, Q, HEADER_BASE, " ", NULL);
    fprintf(file, "-->\n");
  }
  fprintf(file, "<graphml xmlns=\"http://graphml.graphdrawing.org/xmlns\"\n"
    "  xmlns:xsi=\"http://www.w3.org/2001/XMLSchema-instance\"\n"
    "  xmlns:y=\"http://www.yworks.com/xml/graphml\"\n"
    "  xsi:schemaLocation=\"http://graphml.graphdrawing.org/xmlns "
    "http://graphml.graphdrawing.org/xmlns/1.0/graphml.xsd "
    "http://www.yworks.com/xml/schema/graphml/1.1/ygraphml.xsd\">\n");
  fprintf(file, "  <key id=\"geom\" for=\"node\" yfiles.type=\"nodegraphics\"/>\n");
  fprintf(file, "  <graph id=\"%s\" edgedefault=\"%sdirected\">\n", Q->gName, Q->directed ? "" : "un");

  double xScale, yScale;
  if (VIEW.scale == NULL || Q->xy == NULL || Q->xy->pos == NULL) {
    xScale = yScale = 1.;
  } else if (strcmp(VIEW.scale, "auto") == 0) {
    xScale = 500. / (Q->xy->bbox.xMax - Q->xy->bbox.xMin);
    yScale = 500. / (Q->xy->bbox.yMax - Q->xy->bbox.yMin);
  } else {
    int nbValues = sscanf(VIEW.scale, "%lf ,%lf", &xScale, &yScale);
    if (nbValues == 1) {
      yScale = xScale;
    }
  }
  for (int i = 0; i < Q->n; ++i) {
    if (Q->xy == NULL || Q->xy->pos == NULL) {
      fprintf(file, "    <node id=\"%d\"/>\n", i);
    } else {
      fprintf(file, "    <node id=\"%d\">\n", i);
      fprintf(file, "      <data key=\"geom\">\n");
      fprintf(file, "        <y:ShapeNode>\n");
      fprintf(file, "          <y:Geometry x=\"%lf\" y=\"%lf\"/>\n",
        Q->xy->pos[i].x * xScale, Q->xy->pos[i].y * yScale);
      fprintf(file, "        </y:ShapeNode>\n");
      fprintf(file, "      </data>\n");
      fprintf(file, "    </node>\n");
    }
  }
}


void OutGraphmlEnd(FILE * file, query * Q, int * d)
/* Fin de la sortie du format GraphML. */
{
  fprintf(file, "  </graph>\n");
  fprintf(file, "</graphml>\n");
  if (FORMAT.header) {
    fprintf(file, "<!--\n");
    Header(file, Q, HEADER_EDGES, " ", d);
    fprintf(file, "-->\n");
  }
}
