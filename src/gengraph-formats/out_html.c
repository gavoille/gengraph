#include "out.h"
#include "format.h"
#include "color.h"
#include <gengraph/xy.h>
#include <gengraph/comput/misc.h>

#include <ctype.h>


void OutHtmlInit(HM_OStream * stream, query * Q, int d[Q->n])
/* Début de la sortie du format HTML. */
{
  OUT.vSize = 11. * VIEW.vSize;

  #define VISJS_JS "vis-network.min.js"
  #define VISJS_CDN_URL "https://cdnjs.cloudflare.com/ajax/libs/vis-network/9.1.7/standalone/umd/"

  hm_printf(stream, "<!DOCTYPE html>\n");

  if (FORMAT.header) {
    hm_printf(stream, "<!--\n");
    Header(stream, Q, " ", d);
    hm_printf(stream, "-->\n");
  }

  hm_printf(stream, "<html lang=\"fr\">\n");

  hm_printf(stream, "<head>\n");
  hm_printf(stream, "<meta charset=\"utf-8\" />\n");
  if (FORMAT.printCmd != NULL) {
    hm_printf(stream, "<title>");
    FORMAT.printCmd(stream);
    hm_printf(stream, "</title>\n\n");
  }
  hm_printf(stream, "<script>\n");
  hm_printf(stream, "  function load_script(url) {\n");
  hm_printf(stream, "    var elem=document.createElement('script');\n");
  hm_printf(stream, "    elem.src=url;\n");
  hm_printf(stream, "    document.head.appendChild(elem);\n");
  hm_printf(stream, "  }\n");
  hm_printf(stream, "</script>\n\n");
  hm_printf(stream, "<script src=\"%s\"\n", VISJS_JS);
  hm_printf(stream, "  onerror=\"load_script('%s');\"></script>\n\n", VISJS_CDN_URL VISJS_JS);
  hm_printf(stream, "<style>\n");
  hm_printf(stream, "  html, body, #G { margin: 0; height: 100%%; }\n");
  hm_printf(stream, "</style>\n");
  hm_printf(stream, "</head>\n\n");

  hm_printf(stream, "<body>\n");
  hm_printf(stream, "<div id=\"G\"></div>\n");
  if (VIEW.caption != NULL) {
    hm_printf(stream, "<p style=\"position: fixed; bottom: 0; width: 100%%; text-align: center;\">%s</p>\n", FormatCaption(Q, VIEW.caption).s);
  }
  hm_printf(stream, "<script>\nwindow.onload = function() {\n\n");
  hm_printf(stream, "var E = new vis.DataSet([\n"); // pour les arêtes
}


void OutHtmlEnd(HM_OStream * stream, query * Q, int d[Q->n])
/* Fin de la sortie du format HTML. */
{
  hm_printf(stream, "]);\n\n"); // fin de E = [...]

  bool const usePos = Q->xy != NULL && !VIEW.noPos;
  double xScale, yScale;
  ComputePixelsScales(Q, 1., &xScale, &yScale);

  hm_printf(stream, "var V = new vis.DataSet([\n");
  struct vsize_deg_info sizeInfo;
  if (FORMAT.vSize == 1 && Q->n > 0){ // taille en fonction du degré
    sizeInfo = GetInfoForDegVSize(Q->n, d);
  }
  color_data colData = GetColorData(Q, d);
  for (int u = 0; u < Q->n; ++u) {
    hm_printf(stream, "  { id: %d, %s: \"%s\"", u, FORMAT.label.type != 0 ? "label" : "title", QueryName(Q, u));
    if (colData.nb > 0) {
      color c = colData.colors[colData.vColIndices[u]];
      hm_printf(stream, ", color: \"#%02x%02x%02x\"", c.r, c.g, c.b);
    }
    if (usePos) {
      hm_printf(stream, ", x: %lf, y: %lf, fixed: true", Q->xy->pos[u].x * xScale * 1000., Q->xy->pos[u].y * yScale * 1000.);
    }
    if (FORMAT.vSize == 1){
      double sz = sizeInfo.minSize + sizeInfo.stepSize * (d[u] - sizeInfo.minDeg);
      hm_printf(stream, ", size: %lf, font: { size: %lf }", sz, sz);
    }
    hm_printf(stream, " },\n");
  }
  free(colData.colors);
  free(colData.vColIndices);
  hm_printf(stream, "]);\n\n");

  hm_printf(stream, "var container = document.getElementById('G');\n");
  hm_printf(stream, "var data = { nodes: V, edges: E };\n");
  hm_printf(stream, "var options = {\n");
  char const * lang = getenv("LANG");
  if (lang != NULL) {
    if (has_prefix(lang, "pt_BR") && !isalnum((unsigned char)lang[lit_strlen("pt_BR")])) {
      hm_printf(stream, "  locale: 'pt-br',\n");
    } else {
      char const * const supportedLangs[] = { "en", "de", "es", "fr", "it", "nl", "ru" };
      for (size_t langNum = 0; langNum < array_len(supportedLangs); ++langNum) {
        if (has_prefix(lang, supportedLangs[langNum]) && !isalnum((unsigned char)lang[strlen(supportedLangs[langNum])])) {
          hm_printf(stream, "  locale: '%s',\n", supportedLangs[langNum]);
          break;
        }
      }
    }
  }
  hm_printf(stream, "  interaction: { hover: true, multiselect: true, selectable: true },\n");
  hm_printf(stream, "  manipulation: { enabled: true },\n"); // pour l'edition
  hm_printf(stream, "  layout: { randomSeed: %" PRIu32 " },\n", RAND()); // pour un dessin dépendant de la seed de gengraph

  bool innerLabel = FORMAT.label.type != 0 && !FORMAT.label.outer;
  hm_printf(stream, "  nodes: {\n");
  hm_printf(stream, "    shape: '%s',\n", innerLabel ? "ellipse" : "dot");
  hm_printf(stream, "    size: %lf,\n", OUT.vSize); // n'a aucun effet s'il y a des libellés
  if (innerLabel) {
    hm_printf(stream, "    font: { size: %lf },\n", OUT.vSize);
  }
  hm_printf(stream, "    color: {\n");
  hm_printf(stream, "      border: 'black', background: '%s',\n", innerLabel ? "#dddddd" : "black");
  hm_printf(stream, "      highlight: { border: 'red', background: '#ff7f7f' },\n");
  hm_printf(stream, "      hover: { border: 'blue', background: 'lightblue' }\n");
  hm_printf(stream, "    }\n");
  hm_printf(stream, "  },\n");

  hm_printf(stream, "  edges: {\n");
  hm_printf(stream, "    width: 2,\n");
  hm_printf(stream, "    color: { color: 'black', highlight: 'red', hover: 'blue' },\n");
  if (usePos) {
    hm_printf(stream, "    smooth: false,\n");
  }
  if (Q->directed) {
    hm_printf(stream, "    arrows: { to: { enabled: true } },\n");
  }
  hm_printf(stream, "  }\n");

  hm_printf(stream, "};\n");
  hm_printf(stream, "new vis.Network(container, data, options);\n\n");
  hm_printf(stream, "};\n");
  hm_printf(stream, "</script>\n");
  hm_printf(stream, "</body>\n");

  hm_printf(stream, "</html>\n");
}
