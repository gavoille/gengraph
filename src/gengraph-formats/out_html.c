#include "internal.h"
#include "color.h"
#include <gengraph/xy.h>
#include <gengraph/util/misc.h>
#include <gengraph-cli/settings.h>
#include <gengraph-cli/util.h>

#include <ctype.h>


void OutHtmlInit(FILE * file, query * Q)
/* Début de la sortie du format HTML. */
{
  OUT.vSize = 11. * VIEW.vSize;

  #define VISJS_JS "vis-network.min.js"
  #define VISJS_CDN_URL "https://cdnjs.cloudflare.com/ajax/libs/vis-network/9.1.7/standalone/umd/"
  fprintf(file, "<!DOCTYPE html>\n");
  fprintf(file, "<html lang=\"fr\">\n");
  fprintf(file, "<head>\n");
  fprintf(file, "<meta charset=\"utf-8\" />\n");
  fprintf(file, "<title>%s</title>\n\n",GetInvocationCmd().s);
  fprintf(file, "<script>\n");
  fprintf(file, "  function load_script(url) {\n");
  fprintf(file, "    var elem=document.createElement('script');\n");
  fprintf(file, "    elem.src=url;\n");
  fprintf(file, "    document.head.appendChild(elem);\n");
  fprintf(file, "  }\n");
  fprintf(file, "  function load_style(url) {\n");
  fprintf(file, "    var elem=document.createElement('link');\n");
  fprintf(file, "    elem.rel='stylesheet';\n");
  fprintf(file, "    elem.href=url;\n");
  fprintf(file, "    document.head.appendChild(elem);\n");
  fprintf(file, "  }\n");
  fprintf(file, "</script>\n\n");
  fprintf(file, "<script src=\"%s\"", VISJS_JS);
  fprintf(file, "  onerror=\"load_script('%s');\"></script>\n\n", VISJS_CDN_URL VISJS_JS);
  fprintf(file, "<style>\n");
  fprintf(file, "  html, body, #G { margin: 0; height: 100%%; }\n");
  fprintf(file, "</style>\n");
  fprintf(file, "</head>\n\n");
  fprintf(file, "<body>\n");
  fprintf(file, "<div id=\"G\"></div>\n");
  if (VIEW.caption != NULL) {
    fprintf(file, "<p style=\"position: fixed; bottom: 0; width: 100%%; text-align: center;\">%s</p>\n", FormatCaption(Q, VIEW.caption));
  }
  fprintf(file, "<script>\nwindow.onload = function() {\n\n");
  fprintf(file, "var E = new vis.DataSet([\n"); // pour les arêtes
}


void OutHtmlEnd(FILE * file, query * Q)
/* Fin de la sortie du format HTML. */
{
  fprintf(file, "]);\n\n"); // fin de E = [...]

  bool const usePos = Q->xy != NULL && !VIEW.noPos;
  fprintf(file, "var V = new vis.DataSet([\n");
  struct { int minDeg; double smin, alpha; } sizeInfo;
  if(FORMAT.vSize && Q->n>0){ // taille en fonction du degré
    struct deg_info info=ComputeDegInfo(Q);
    sizeInfo.minDeg=info.minDeg;
    sizeInfo.smin=OUT.vSize;
    sizeInfo.alpha=(info.maxDeg==info.minDeg)? 0 : sizeInfo.smin*(VSIZEK-1)/(double)(info.maxDeg-info.minDeg);
  }
  color_data colData=GetColorData(Q);
  for(int u=0;u<Q->n;u++){
    fprintf(file, "  { id: %d, %s: \"%s\"",u,FORMAT.label!=0?"label":"title",VertexName(Q,u,true));
    if(colData.nb>0){
      color c=colData.colors[colData.vColIndices[u]];
      fprintf(file, ", color: \"#%02x%02x%02x\"",c.r,c.g,c.b);
    }
    if(usePos){
      fprintf(file, ", x: %lf, y: %lf, fixed: true", Q->xy->pos[u].x * 1000, Q->xy->pos[u].y * 1000);
    }
    if(FORMAT.vSize==1){
      double sz=sizeInfo.smin + sizeInfo.alpha*(OUT.d[u]-sizeInfo.minDeg);
      fprintf(file, ", size: %lf, font: { size: %lf }",sz,sz);
    }
    fprintf(file, " },\n");
  }
  free(colData.colors);
  free(colData.vColIndices);
  fprintf(file, "]);\n\n");

  fprintf(file, "var container = document.getElementById('G');\n");
  fprintf(file, "var data = { nodes: V, edges: E };\n");
  fprintf(file, "var options = {\n");
  cstring lang = getenv("LANG");
  if (lang != NULL) {
    if (has_prefix(lang, "pt_BR") && !isalnum(lang[STRING_LEN("pt_BR")])) {
      fprintf(file, "  locale: 'pt-br',\n");
    } else {
      cstring const supportedLangs[] = { "en", "de", "es", "fr", "it", "nl", "ru" };
      for (int langNum = 0; langNum < ARRAY_SIZE(supportedLangs); ++langNum) {
        if (has_prefix(lang, supportedLangs[langNum]) && !isalnum(lang[strlen(supportedLangs[langNum])])) {
          fprintf(file, "  locale: '%s',\n", supportedLangs[langNum]);
          break;
        }
      }
    }
  }
  fprintf(file, "  interaction: { hover: true, multiselect: true, selectable: true },\n");
  fprintf(file, "  manipulation: { enabled: true },\n"); // pour l'edition
  fprintf(file, "  layout: { randomSeed: %u },\n",(unsigned)RAND()); // pour un dessin dépendant de la seed de gengraph
  fprintf(file, "  nodes: {\n");
  fprintf(file, "    shape: '%s',\n",(FORMAT.label>0)?"ellipse":"dot");
  fprintf(file, "    size: %lf,\n",OUT.vSize);
  if(FORMAT.label>0) fprintf(file, "    font: { size: %lf },\n",OUT.vSize); // « size » n'a aucun effet dans ce cas
  fprintf(file, "    color: {\n");
  fprintf(file, "      border: 'black', background: '%s',\n",(FORMAT.label>0)?"#dddddd":"black");
  fprintf(file, "      highlight: { border: 'red', background: '#ff7f7f' },\n");
  fprintf(file, "      hover: { border: 'blue', background: 'lightblue' }\n");
  fprintf(file, "    }\n");
  fprintf(file, "  },\n");
  fprintf(file, "  edges: {\n");
  fprintf(file, "    width: 2,\n");
  fprintf(file, "    color: { color: 'black', highlight: 'red', hover: 'blue' },\n");
  if(usePos) fprintf(file, "    smooth: false,\n");
  if(Q->directed) fprintf(file, "    arrows: { to: { enabled: true } },\n");
  fprintf(file, "  }\n");
  fprintf(file, "};\n");
  fprintf(file, "new vis.Network(container, data, options);\n");
  fprintf(file, "\n};\n</script>\n");
  fprintf(file, "</body>\n");
  fprintf(file, "</html>\n");
}
