#include "internal.h"
#include "color.h"
#include <gengraph/xy.h>
#include <gengraph-cli/settings.h>
#include <gengraph-cli/util.h>

#include <ctype.h>


void OutHtmlInit(query* Q)
{
  OUT.vSize = 11. * VIEW.vSize;

  #define VISJS_JS "vis-network.min.js"
  #define VISJS_CDN_URL "https://cdnjs.cloudflare.com/ajax/libs/vis-network/9.1.7/standalone/umd/"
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
  printf("<script src=\"%s\"", VISJS_JS);
  printf("  onerror=\"load_script('%s');\"></script>\n\n", VISJS_CDN_URL VISJS_JS);
  printf("<style>\n");
  printf("  html, body, #G { margin: 0; height: 100%%; }\n");
  printf("</style>\n");
  printf("</head>\n\n");
  printf("<body>\n");
  printf("<div id=\"G\"></div>\n");
  if(VIEW.caption!=NULL){
    printf("<p style=\"position: fixed; bottom: 0; width: 100%%; text-align: center;\">%s</p>\n",VIEW.caption);
  }
  printf("<script>\nwindow.onload = function() {\n\n");
  printf("var E = new vis.DataSet([\n"); // pour les arêtes
}


void OutHtmlEnd(query* Q)
{
  printf("]);\n\n"); // fin de E = [...]

  bool const usePos = Q->xy != NULL && !VIEW.noPos;
  printf("var V = new vis.DataSet([\n");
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
    printf("  { id: %d, %s: \"%s\"",u,FORMAT.label!=0?"label":"title",VertexName(Q,u,true));
    if(colData.nb>0){
      color c=colData.colors[colData.vColIndices[u]];
      printf(", color: \"#%02x%02x%02x\"",c.r,c.g,c.b);
    }
    if(usePos){
      printf(", x: %lf, y: %lf, fixed: true", Q->xy->pos[u].x * 1000, Q->xy->pos[u].y * 1000);
    }
    if(FORMAT.vSize==1){
      double sz=sizeInfo.smin + sizeInfo.alpha*(GRAPH.INC[u]-sizeInfo.minDeg);
      printf(", size: %lf, font: { size: %lf }",sz,sz);
    }
    printf(" },\n");
  }
  for(int y=0;y<GRAPH.NEXTRA;y++){
    int u=y+Q->n;
    printf("  { id: %d, %s: \"%s\" },\n",u,FORMAT.label!=0?"label":"title",VertexName(Q,u,true));
  }
  free(colData.colors);
  free(colData.vColIndices);
  printf("]);\n\n");

  printf("var container = document.getElementById('G');\n");
  printf("var data = { nodes: V, edges: E };\n");
  printf("var options = {\n");
  cstring lang = getenv("LANG");
  if (lang != NULL) {
    if (has_prefix(lang, "pt_BR") && !isalnum(lang[STRING_LEN("pt_BR")])) {
      printf("  locale: 'pt-br',\n");
    } else {
      cstring const supportedLangs[] = { "en", "de", "es", "fr", "it", "nl", "ru" };
      for (int langNum = 0; langNum < ARRAY_SIZE(supportedLangs); ++langNum) {
        if (has_prefix(lang, supportedLangs[langNum]) && !isalnum(lang[strlen(supportedLangs[langNum])])) {
          printf("  locale: '%s',\n", supportedLangs[langNum]);
          break;
        }
      }
      if (has_prefix(lang, "fr") && !isalnum(lang[STRING_LEN("fr")])) {
        static cstring const visFrStrs[][2] = { // meilleure traduction que celle de la bibliothèque
            { "edit", "Modifier" },
            { "del", "Supprimer la sélection" },
            { "back", "Retour" },
            { "addNode", "Ajouter un sommet" }, // dans notre cas, on préfère les mots « sommet » et « arête »
            { "addEdge", "Ajouter une arête" }, // de la théorie des graphes, plutôt que « nœud » et « lien »
            { "editNode", "Modifier le sommet" },
            { "editEdge", "Modifier l’arête" },
            { "addDescription", "Cliquez dans le vide pour ajouter un sommet." },
            { "edgeDescription", "Cliquez sur un sommet et glissez l’arête jusqu’à un autre sommet pour les connecter." },
            { "editEdgeDescription", "Cliquez sur un point de contrôle et glissez-le vers un sommet pour y connecter l’arête." },
            { "createEdgeError", "Les arêtes ne peuvent pas être reliées à des agrégats." },
            { "deleteClusterError", "Les agrégats ne peuvent pas être supprimés." },
            { "editClusterError", "Les agrégats ne peuvent pas être supprimés." },
          };
        printf("  locales: { fr: {\n");
        for (int i = 0; i < ARRAY_SIZE(visFrStrs); ++i) {
          printf("    %s: \"%s\",\n", visFrStrs[i][0], visFrStrs[i][1]);
        }
        printf("  } },\n");
      }
    }
  }
  printf("  interaction: { hover: true, multiselect: true, selectable: true },\n");
  printf("  manipulation: { enabled: true },\n"); // pour l'edition
  printf("  layout: { randomSeed: %u },\n",SETT.seed); // pour un dessin dépendant de la seed de gengraph
  printf("  nodes: {\n");
  printf("    shape: '%s',\n",(FORMAT.label>0)?"ellipse":"dot");
  printf("    size: %lf,\n",OUT.vSize);
  if(FORMAT.label>0) printf("    font: { size: %lf },\n",OUT.vSize); // « size » n'a aucun effet dans ce cas
  printf("    color: {\n");
  printf("      border: 'black', background: '%s',\n",(FORMAT.label>0)?"#dddddd":"black");
  printf("      highlight: { border: 'red', background: '#ff7f7f' },\n");
  printf("      hover: { border: 'blue', background: 'lightblue' }\n");
  printf("    }\n");
  printf("  },\n");
  printf("  edges: {\n");
  printf("    width: 2,\n");
  printf("    color: { color: 'black', highlight: 'red', hover: 'blue' },\n");
  if(usePos) printf("    smooth: false,\n");
  printf("  }\n");
  printf("};\n");
  printf("new vis.Network(container, data, options);\n");
  printf("\n};\n</script>\n");
  printf("</body>\n");
  printf("</html>\n");
}
