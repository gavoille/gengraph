#include "internal.h"
#include "color.h"
#include <gengraph/util/misc.h>
#include <gengraph/xy.h>
#include <gengraph-cli/settings.h>
#include <gengraph-cli/util.h>


main_graph_data GRAPH = {};

format_settings FORMAT = {
    .vertex0 = -1,
    .width = 12,
  };

view_settings VIEW = { .vSize = 1., .dot = { .eLen = 1., .filter = "neato" } };

out_info OUT;


struct deg_info ScanINC(void)
/*
  Calcule le degré max, le degré min et le nombre d'arêtes du graphe
  enregistré dans GRAPH.
*/
{
  struct deg_info info = { .minDeg = GRAPH.NF < 1 ? 0 : INT_MAX };
  for (int i = 0; i < GRAPH.NF; ++i) {
    int d = GRAPH.INC[GRAPH.VF[i]]; // d=degré du i-ème sommet existant
    info.maxDeg = max(info.maxDeg, d);
    info.minDeg = min(info.minDeg, d);
    info.nbEdges += d;
  }
  info.nbEdges >>= 1;
  return info;
}


void Header(int flags)
/* Affiche et calcule un préambule, dont les éléments sont déterminés par flags. */
{
  // affichage de la date, nom du graphe, ligne de commande et de n
  if(flags&HEADER_BASE){
    printf("//\n");
    printf("// %s - seed=%u\n",CurDateTimeStr(),SETT.seed);
    printf("// %s\n",GetInvocationCmd().s);
    printf("// n=%d",GRAPH.NF);
  }

  // affichage du nombre d'arêtes, maxdeg et mindeg
  if(flags&HEADER_EDGES){
    struct deg_info info=ScanINC();
    if(!(flags&HEADER_BASE)) printf("//\n//");
    printf(" m=%d",info.nbEdges);
    printf(" maxdeg=%d",info.maxDeg);
    printf(" mindeg=%d",info.minDeg);
  }

  if(flags!=0) printf("\n//\n");
}


string VertexName(query* Q, int i, bool asLabel)
/*
  Routine servant plusieurs fois dans Out(Q) pour l'affichage à la
  volée du sommet i. On renvoie le nom du sommet à afficher dans
  Q->name. Par défaut c'est GRAPH.V[i]. Dans le cas où on veut un
  libellé (asLabel), ou au format standard, on affiche le nom donné
  par Q->adj(Q) et QUERY_NAME, ou bien les coordonnées Q->xy->pos
  suivant le cas (|FORMAT.label|==3).

  Modifie : Q->i, Q->code, Q->name
*/
{
  if (FORMAT.format == GG_F_SIMPLE) asLabel = true;
  if (i < Q->n) { // sommet du graphe initial
    sprintf(Q->name, "%d", GRAPH.V == NULL ? i : GRAPH.V[i]); // par défaut name="GRAPH.V[i]"
    if (asLabel) {
      if (abs(FORMAT.label) == 1) {
        Q->i = i; QueryCall(Q, NAME); // éventuellement, ne fait rien
      } else if (abs(FORMAT.label) == 3 && Q->xy != NULL) {
        sprintf(Q->name, "(%lg,%lg)", Q->xy->pos[i].x, Q->xy->pos[i].y);
      }
    }
  } else { // sommet non présent dans le graphe initial (-star...)
    sprintf(Q->name, asLabel && abs(FORMAT.label) == 1 ? "+%d" : "%d", i - Q->n + GRAPH.NF + FORMAT.shift);
  }
  return Q->name;
}


void Out(query* Q)
/*
  Produit la sortie suivant le format FORMAT.format.

  Si FORMAT.header=1, alors Out() doit se charger d'afficher un en-tête.

  Si (Q->genProd & GENPROD_MEM) != 0 alors Out() doit se charger de créer et de remplir la
  liste d'adjacence du graphe GRAPH.GF. Pour cela une liste (type "gdesc_t") est créée et
  progressivement remplie. À la fin, on calcule GRAPH.GF avec List2Graph().
*/
{
  static gdesc_t * GL, * * GL_next; // pour la génération de GRAPH.GF : tête, prochain

  int const i = Q->i;
  int j = Q->j;

  switch (Q->code) {

  case QUERY_INIT:
    //------------------------------------
    // initialise la procédure de sortie
    //------------------------------------

    if (FORMAT.format == GG_F_MATRIX || FORMAT.format == GG_F_SMATRIX || FORMAT.format == GG_F_LIST ||
          // trois formats et la plupart des cas de vColor requièrent que le graphe soit stocké en mémoire
        COLOR.vColor >= VCOLOR_DEGM || COLOR.list) {
      Q->genProd |= GENPROD_MEM;
    }

    OUT.cpt = 0;
    OUT.last = -1;
    if ((Q->genProd & GENPROD_MEM) != 0) {
      GL = NULL;
      GL_next = &GL;
    }

    switch (FORMAT.format) {
    case GG_F_SIMPLE:
      if(FORMAT.header) Header(HEADER_BASE);
      OUT.termS = "";
      OUT.edgeS = Q->directed ? "->" : "-";
      break;

    case GG_F_DOT:
      OutDotInit(Q);
      break;

    case GG_F_HTML:
      OutHtmlInit(Q);
      break;
    }
    break;


  case QUERY_END:
    //----------------------------------
    // termine (et déinitialise) la procédure de sortie
    //----------------------------------

    if ((Q->genProd & GENPROD_MEM) != 0){ // on crée GRAPH.GF en fonction de la liste GL
      GRAPH.extraFirst = Q->n;
      GRAPH.GF = List2Graph(GL, GCONV_USE_GLOBAL_SUBGRAPH); // initialise GRAPH.GF
    }

    switch(FORMAT.format){
    case GG_F_SIMPLE:
      if(OUT.cpt>0 || GRAPH.NF<=0) printf("\n"); // newline si fini avant la fin de ligne
      if(FORMAT.header) Header(HEADER_EDGES);
      break;

    case GG_F_DOT:
      OutDotEnd(Q);
      break;

    case GG_F_NO:
      if(FORMAT.header && (Q->genProd & GENPROD_OUTPUT) != 0) Header(HEADER_BASE | HEADER_EDGES);
      break;

    case GG_F_LIST:
      if(FORMAT.header) Header(HEADER_BASE | HEADER_EDGES);
      PrintGraphList(GRAPH.GF);
      break;

    case GG_F_MATRIX:
    case GG_F_SMATRIX:
      if(FORMAT.header) Header(HEADER_BASE | HEADER_EDGES);
      PrintGraphMatrix(GRAPH.GF);
      break;

    case GG_F_XY:{
      if(FORMAT.header) Header(HEADER_BASE | HEADER_EDGES);
      char fmt[17]="%lf %lf\n"; // format d'affichage Q->xy->pos par défaut, soit 6 digits
      if(Q->xy==NULL) FatalError(GGERR_NO_COORDINATES_IN_GRAPH);
      printf("%d\n",GRAPH.NF); // nombre de sommets final
      point const *pos=Q->xy->pos;
      if(Q->xy->round>=DBL_DIG){ // par défaut vérifie si que coordonnées entières
        int x=0; while(x<GRAPH.NF && pos[x].x==floor(pos[x].x) && pos[x].y==floor(pos[x].y)) x++;
        if(x==GRAPH.NF) Q->xy->round=0; // si que des coordonnées entières, on fait comme si Q->xy->round=0
      }
      if(Q->xy->round<DBL_DIG){ // construit le nouveau format
        int r=max(Q->xy->round,0); // si Q->xy->round<0 -> 0
        sprintf(fmt,"%%.%dlf %%.%dlf\n",r,r);
      }
      for(int y=0;y<GRAPH.NF;y++){ // affiche les coordonnées au format fmt
        int x=GRAPH.VF[y]; // le sommet x existe
        printf(fmt,pos[x].x,pos[x].y);
      }
    } break;

    case GG_F_HTML:
      OutHtmlEnd(Q);
      break;

    default: assert(false); // aucun format n'échappe à QUERY_END
    }

    GRAPH.NF += GRAPH.NEXTRA;
    GRAPH.NEXTRA = 0;

    break; // QUERY_END


  case QUERY_ISOL: j = -1;
  case QUERY_ADJ:
    //-----------------------------------------
    // affichage à la volée : "i-j", "i" ou "-j"
    //-----------------------------------------

    if ((Q->genProd & GENPROD_MEM) != 0) {
      GL_next = GDesc_Insert(GL_next, i, T_NODE); // on ajoute i
      if (j >= 0) GL_next = GDesc_Insert(GL_next, j, Q->directed ? T_ARC : T_EDGE); // on ajoute ->j ou -j
      if (COLOR.list) break; // ne rien faire d'autre si "-vcolor list".
    }

    switch (FORMAT.format) {
    // si format matrix, smatrix, etc., ne rien faire, c'est fait par QUERY_END

    case GG_F_SIMPLE:
    case GG_F_DOT:
      if (j < 0 || i != OUT.last) {
        if (OUT.cpt > 0) printf("%s ", OUT.termS);
        printf("%s", VertexName(Q, i, false));
      }
      OUT.last = j; // si i=OUT.last, alors affiche -j ou ->j. Si j<0 alors OUT.last<0
      if (j >= 0) printf("%s%s", OUT.edgeS, VertexName(Q, j, false));
      if (++OUT.cpt == FORMAT.width) {
        OUT.cpt = 0; OUT.last = -1;
        printf("%s\n", OUT.termS);
      }
      break;

    case GG_F_HTML:
      printf("  { from: %d, to: %d },\n", i, j);
      break;
    }
    break; // termine QUERY_ADJ

  }
}
