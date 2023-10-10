#include "internal.h"
#include "color.h"
#include <gengraph-cli/settings.h>
#include <gengraph-cli/util.h>


void OutHtmlInit(query* Q)
{
  OUT.vSize = 25. * VIEW.vSize;

  #define VISJS_JS "vis.min.js"
  #define VISJS_CSS "vis.min.css"
  #define VISJS_CDN_URL "https://cdnjs.cloudflare.com/ajax/libs/vis/4.21.0/"
  printf("<!DOCTYPE html>\n");
  printf("<html lang=\"fr\">\n");
  printf("<head>\n");
  printf("<meta charset=\"utf-8\" />\n");
  printf("<title>%s</title>\n\n",GetInvocationCmd().s);
  printf("<script>\n");
  printf("  function load_script(url) {\n");
  printf("    var elem=document.createElement('script');\n");
  printf("    elem.src=url;\n");
  printf("    document.head.appendChild(elem);\n");
  printf("  }\n");
  printf("  function load_style(url) {\n");
  printf("    var elem=document.createElement('link');\n");
  printf("    elem.rel='stylesheet';\n");
  printf("    elem.href=url;\n");
  printf("    document.head.appendChild(elem);\n");
  printf("  }\n");
  printf("</script>\n\n");
  printf("<script src=\"" VISJS_JS "\"");
  printf("  onerror=\"load_script('" VISJS_CDN_URL VISJS_JS "');\"></script>\n\n");
  printf("<link href=\"" VISJS_JS "\" rel=\"stylesheet\" type=\"text/css\"");
  printf("  onerror=\"load_style('" VISJS_CDN_URL VISJS_CSS "');\" />\n\n");
  printf("<style type=\"text/css\">\n");
  printf("  html, body { padding: 0; margin: 0; width: 100%%; height: 100%%; }\n");
  printf("  #G { width: 100%%; height: 100%%; }\n");
  printf("</style>\n");
  printf("</head>\n\n");
  printf("<body>\n");
  printf("<div id=\"G\"></div>\n");
  printf("<script>\nwindow.onload = function() {\n\n");
  printf("var E = new vis.DataSet([\n"); // pour les arêtes
}


void OutHtmlEnd(query* Q)
{
  printf("]);\n\n"); // fin de E = [...]

  printf("var V = new vis.DataSet([\n");
  struct { int minDeg; double smin, alpha; } sizeInfo;
  if(SETT.vSize && GRAPH.NF>0){ // taille en fonction du degré
    struct deg_info info=ScanINC();
    sizeInfo.minDeg=info.minDeg;
    sizeInfo.smin=OUT.vSize/5.;
    sizeInfo.alpha=(info.maxDeg==info.minDeg)? 0 : sizeInfo.smin*(VSIZEK-1)/(double)(info.maxDeg-info.minDeg);
  }
  color_data colData=GetColorData();
  for(int y=0;y<GRAPH.NF;y++){
    int x=GRAPH.VF[y];
    printf("  { id: %d, %s: \"%s\"",x,SETT.label!=0?"label":"title",VertexName(Q,x,true));
    if(colData.nb>0){
      color c=colData.colors[colData.vColIndices[x]];
      printf(", color: \"#%02x%02x%02x\"",c.r,c.g,c.b);
    }
    if(SETT.vSize || VIEW.vSize != 1.) printf(", size: %lf",sizeInfo.smin + sizeInfo.alpha*(GRAPH.INC[x]-sizeInfo.minDeg));
    printf(" },\n");
  }
  for(int y=0;y<GRAPH.NEXTRA;y++){
    int x=y+Q->n;
    printf("  { id: %d, %s: \"%s\"",x,SETT.label!=0?"label":"title",VertexName(Q,x,true));
    if(colData.nb>0){
      color c=colData.colors[colData.vColIndices[x]];
      printf(", color: \"#%02x%02x%02x\"",c.r,c.g,c.b);
    }
    if(VIEW.vSize != 1.) printf(", size: %lf",sizeInfo.smin + sizeInfo.alpha*(GRAPH.INC[x]-sizeInfo.minDeg));
    printf(" },\n");
  }
  free(colData.colors);
  free(colData.vColIndices);
  printf("]);\n\n");

  printf("var container = document.getElementById('G');\n");
  printf("var data = { nodes: V, edges: E };\n");
  printf("var options = {\n");
  cstring lang = getenv("LANG");
  if (getenv("LANG") != NULL && lang[0] != '\0' && lang[1] != '\0') {
    printf("  locale: '%c %c',\n", lang[0], lang[1]);
    if (has_prefix(lang, "fr")) {
      static cstring const visFrStrs[][2] = {
        { "edit", "Modifier" },
        { "del", "Supprimer la sélection" },
        { "back", "Retour" },
        { "addNode", "Ajouter un nœud" },
        { "addEdge", "Ajouter une arête" },
        { "editNode", "Modifier le sommet" },
        { "editEdge", "Modifier l’arête" },
        { "addDescription", "Cliquez dans le vide pour ajouter un sommet." },
        { "edgeDescription", "Cliquez sur un sommet et glissez l’arête jusqu’à un autre sommet pour les connecter." },
        { "editEdgeDescription", "Cliquez sur les points de contrôle et glissez-les vers un sommet pour les y connecter." },
        { "createEdgeError", "Impossible de relier les arêtes à un amas." },
        { "deleteClusterError", "Impossible de supprimer les amas." },
        { "editClusterError", "Impossible de modifier les amas." },
      };
    }
  }
  printf("  interaction: { hover: true, multiselect: true, selectable: true },\n");
  printf("  manipulation: { enabled: true },\n"); // pour l'edition
  printf("  layout: { randomSeed: %u },\n",SETT.seed); // pour un dessin dépendant de la seed de gengraph
  printf("  nodes: {\n");
  printf("    shape: '%s',\n",(SETT.label>0)?"ellipse":"dot");
  printf("    size: 11,\n"); // taille si pas de label interne
  printf("    color: {\n");
  printf("      border: 'black', background: '%s',\n",(SETT.label>0)?"#dddddd":"black");
  printf("      highlight: { border: 'red', background: '#ff7f7f' },\n");
  printf("      hover: { border: 'blue', background: 'lightblue' }\n");
  printf("    }\n");
  printf("  },\n");
  printf("  edges: { width: 2, color: { color: 'black', highlight: 'red', hover: 'blue' } }\n");
  printf("};\n");
  printf("new vis.Network(container, data, options);\n");
  printf("\n};\n</script>\n");
  printf("</body>\n");
  printf("</html>\n");
}
