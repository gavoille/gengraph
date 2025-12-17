#include "internal.h"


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
    "  xsi:schemaLocation=\"http://graphml.graphdrawing.org/xmlns "
    "http://graphml.graphdrawing.org/xmlns/1.0/graphml.xsd\">\n");
  fprintf(file, "  <graph id=\"%s\" edgedefault=\"%sdirected\">\n", Q->gName, Q->directed ? "" : "un");
  for (int i = 0; i < Q->n; ++i) {
    fprintf(file, "    <node id=\"%d\"/>\n", i);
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
