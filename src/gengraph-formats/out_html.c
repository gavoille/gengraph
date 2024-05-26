#include "internal.h"
#include "color.h"
#include <gengraph/xy.h>
#include <gengraph/util/misc.h>
#include <gengraph-cli/settings.h>
#include <gengraph-cli/util.h>

#include <ctype.h>


void OutHtmlInit(query* Q)
{
  OUT.vSize = 11. * VIEW.vSize;

  #define VISJS_JS "vis-network.min.js"
  #define VISJS_CDN_URL "https://cdnjs.cloudflare.com/ajax/libs/vis-network/9.1.7/standalone/umd/"
  out("<!DOCTYPE html>\n");
  out("<html lang=\"fr\">\n");
  out("<head>\n");
  out("<meta charset=\"utf-8\" />\n");
  out("<title>%s</title>\n\n",GetInvocationCmd().s);
  out("<script>\n");
  out("  function load_script(url) {\n");
  out("    var elem=document.createElement('script');\n");
  out("    elem.src=url;\n");
  out("    document.head.appendChild(elem);\n");
  out("  }\n");
  out("  function load_style(url) {\n");
  out("    var elem=document.createElement('link');\n");
  out("    elem.rel='stylesheet';\n");
  out("    elem.href=url;\n");
  out("    document.head.appendChild(elem);\n");
  out("  }\n");
  out("</script>\n\n");
  out("<script src=\"%s\"", VISJS_JS);
  out("  onerror=\"load_script('%s');\"></script>\n\n", VISJS_CDN_URL VISJS_JS);
  out("<style>\n");
  out("  html, body, #G { margin: 0; height: 100%%; }\n");
  out("</style>\n");
  out("</head>\n\n");
  out("<body>\n");
  out("<div id=\"G\"></div>\n");
  if(VIEW.caption!=NULL){
    out("<p style=\"position: fixed; bottom: 0; width: 100%%; text-align: center;\">%s</p>\n",FormatCaption(Q,VIEW.caption));
  }
  out("<script>\nwindow.onload = function() {\n\n");
  out("var E = new vis.DataSet([\n"); // pour les arêtes
}


void OutHtmlEnd(query* Q)
{
  out("]);\n\n"); // fin de E = [...]

  bool const usePos = Q->xy != NULL && !VIEW.noPos;
  out("var V = new vis.DataSet([\n");
  struct { int minDeg; double smin, alpha; } sizeInfo;
  if(FORMAT.vSize && GRAPH.NF>0){ // taille en fonction du degré
    struct deg_info info=ScanINC();
    sizeInfo.minDeg=info.minDeg;
    sizeInfo.smin=OUT.vSize;
    sizeInfo.alpha=(info.maxDeg==info.minDeg)? 0 : sizeInfo.smin*(VSIZEK-1)/(double)(info.maxDeg-info.minDeg);
  }
  color_data colData=GetColorData();
  for(int y=0;y<GRAPH.NF;y++){
    int u=GRAPH.VF[y];
    out("  { id: %d, %s: \"%s\"",u,FORMAT.label!=0?"label":"title",VertexName(Q,u,true));
    if(colData.nb>0){
      color c=colData.colors[colData.vColIndices[u]];
      out(", color: \"#%02x%02x%02x\"",c.r,c.g,c.b);
    }
    if(usePos){
      out(", x: %lf, y: %lf, fixed: true", Q->xy->pos[u].x * 1000, Q->xy->pos[u].y * 1000);
    }
    if(FORMAT.vSize==1){
      double sz=sizeInfo.smin + sizeInfo.alpha*(GRAPH.INC[u]-sizeInfo.minDeg);
      out(", size: %lf, font: { size: %lf }",sz,sz);
    }
    out(" },\n");
  }
  free(colData.colors);
  free(colData.vColIndices);
  out("]);\n\n");

  out("var container = document.getElementById('G');\n");
  out("var data = { nodes: V, edges: E };\n");
  out("var options = {\n");
  cstring lang = getenv("LANG");
  if (lang != NULL) {
    if (has_prefix(lang, "pt_BR") && !isalnum(lang[STRING_LEN("pt_BR")])) {
      out("  locale: 'pt-br',\n");
    } else {
      cstring const supportedLangs[] = { "en", "de", "es", "fr", "it", "nl", "ru" };
      for (int langNum = 0; langNum < ARRAY_SIZE(supportedLangs); ++langNum) {
        if (has_prefix(lang, supportedLangs[langNum]) && !isalnum(lang[strlen(supportedLangs[langNum])])) {
          out("  locale: '%s',\n", supportedLangs[langNum]);
          break;
        }
      }
    }
  }
  out("  interaction: { hover: true, multiselect: true, selectable: true },\n");
  out("  manipulation: { enabled: true },\n"); // pour l'edition
  out("  layout: { randomSeed: %u },\n",(unsigned)RAND()); // pour un dessin dépendant de la seed de gengraph
  out("  nodes: {\n");
  out("    shape: '%s',\n",(FORMAT.label>0)?"ellipse":"dot");
  out("    size: %lf,\n",OUT.vSize);
  if(FORMAT.label>0) out("    font: { size: %lf },\n",OUT.vSize); // « size » n'a aucun effet dans ce cas
  out("    color: {\n");
  out("      border: 'black', background: '%s',\n",(FORMAT.label>0)?"#dddddd":"black");
  out("      highlight: { border: 'red', background: '#ff7f7f' },\n");
  out("      hover: { border: 'blue', background: 'lightblue' }\n");
  out("    }\n");
  out("  },\n");
  out("  edges: {\n");
  out("    width: 2,\n");
  out("    color: { color: 'black', highlight: 'red', hover: 'blue' },\n");
  if(usePos) out("    smooth: false,\n");
  if(Q->directed) out("    arrows: { to: { enabled: true } },\n");
  out("  }\n");
  out("};\n");
  out("new vis.Network(container, data, options);\n");
  out("\n};\n</script>\n");
  out("</body>\n");
  out("</html>\n");
}
