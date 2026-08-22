#include "out.h"
#include "format.h"
#include <gengraph/xy.h>


void OutGraphmlInit(HM_OutputStream * stream, query * Q, int d[Q->n])
/* Début de la sortie du format GraphML. */
{
  hm_printf(stream, "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n");
  if (FORMAT.header) {
    hm_printf(stream, "<!--\n");
    Header(stream, Q, " ", d);
    hm_printf(stream, "-->\n");
  }
  hm_printf(stream, "<graphml xmlns=\"http://graphml.graphdrawing.org/xmlns\"\n"
    "  xmlns:xsi=\"http://www.w3.org/2001/XMLSchema-instance\"\n"
    "  xmlns:y=\"http://www.yworks.com/xml/graphml\"\n"
    "  xsi:schemaLocation=\"http://graphml.graphdrawing.org/xmlns "
    "http://graphml.graphdrawing.org/xmlns/1.0/graphml.xsd "
    "http://www.yworks.com/xml/schema/graphml/1.1/ygraphml.xsd\">\n");
  hm_printf(stream, "  <key id=\"geom\" for=\"node\" yfiles.type=\"nodegraphics\"/>\n");
  hm_printf(stream, "  <graph id=\"%s\" edgedefault=\"%sdirected\">\n", Q->gName, Q->directed ? "" : "un");

  double xScale, yScale;
  ComputePixelsScales(Q, &xScale, &yScale);
  for (int i = 0; i < Q->n; ++i) {
    if (Q->xy == NULL) {
      hm_printf(stream, "    <node id=\"%d\"/>\n", i);
    } else {
      hm_printf(stream, "    <node id=\"%d\">\n", i);
      hm_printf(stream, "      <data key=\"geom\">\n");
      hm_printf(stream, "        <y:ShapeNode>\n");
      hm_printf(stream, "          <y:Geometry x=\"%lf\" y=\"%lf\"/>\n",
        Q->xy->pos[i].x * xScale, Q->xy->pos[i].y * yScale);
      hm_printf(stream, "        </y:ShapeNode>\n");
      hm_printf(stream, "      </data>\n");
      hm_printf(stream, "    </node>\n");
    }
  }
}


void OutGraphmlEnd(HM_OutputStream * stream, query * Q, int d[Q->n])
/* Fin de la sortie du format GraphML. */
{
  (void)d;
  hm_printf(stream, "  </graph>\n");
  hm_printf(stream, "</graphml>\n");
}
