#include "internal.h"
#include "color.h"
#include <gengraph/util/misc.h>
#include <gengraph/xy.h>
#include <gengraph-cli/settings.h>
#include <gengraph-cli/util.h>

#include <ctype.h>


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


static bool PrintSeedsAux(query * Q, FILE * file, int code)
/*
  Fonction récursive auxiliaire de la fonction PrintSeeds() ci-dessous.
  code == 1 : parenthèse requise devant.
  code == 2 : virgule requise devant.
  Renvoie vrai si une écriture a été faite (ce qui requiert de fermer la
  parenthèse ou de rajouter une virgule).
*/
{
  bool hasChild = false;
  if (!Q->inheritedSeed) {
    if (code == 1) fprintf(file, "(");
    else if (code == 2) fprintf(file, ", ");
    fprintf(file, "%s%s:%" PRIu64, Q->gType, Q->gName, Q->seed);
  }
  int subCode = 1;
  for (size_t i = 0; i < Q->param.QLen; ++i) {
    if (PrintSeedsAux(Q->param.Q[i], file, subCode)) {
      hasChild = true;
      subCode = 2;
    }
  }
  if (!Q->inheritedSeed && hasChild) {
    fprintf(file, ")");
  }
  return !Q->inheritedSeed || hasChild;
}

void PrintSeeds(query * Q, FILE * file)
/*
  Affiche récursivement les graines de Q et de ses sous-requêtes, en
  affichant les noms. Les graines héritées sont sautées.
*/
{ PrintSeedsAux(Q, file, 0); }


void Header(query * Q, int flags)
/* Affiche et calcule un préambule, dont les éléments sont déterminés par flags. */
{
  // affichage de la date, nom du graphe, ligne de commande et de n
  if (flags & HEADER_BASE) {
    out("//\n");
    out("// %s - seeds=", CurDateTimeStr());
    PrintSeeds(Q, FORMAT.file);
    out("\n");
    out("// %s\n", GetInvocationCmd().s);
    out("// n=%d", GRAPH.NF);
  }

  // affichage du nombre d'arêtes, maxdeg et mindeg
  if (flags & HEADER_EDGES) {
    struct deg_info info=ScanINC();
    if (!(flags & HEADER_BASE)) out("//\n//");
    out(" m=%d", info.nbEdges);
    out(" maxdeg=%d", info.maxDeg);
    out(" mindeg=%d", info.minDeg);
  }

  if (flags != 0) out("\n//\n");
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
  sprintf(Q->name, "%d", GRAPH.V == NULL ? i : GRAPH.V[i]); // par défaut name="GRAPH.V[i]"
  if (asLabel) {
    if (abs(FORMAT.label) == 1) {
      Q->i = i; QueryCall(Q, NAME); // éventuellement, ne fait rien
    } else if (abs(FORMAT.label) == 3 && Q->xy != NULL) {
      sprintf(Q->name, "(%lg,%lg)", Q->xy->pos[i].x, Q->xy->pos[i].y);
    }
  }
  return Q->name;
}


string FormatCaption(query * Q, cstring caption)
/* Renvoie la légende formatée. La chaîne renvoyée est à désallouer. */
{
    char buf[1024];
    string bufPtr = buf;
    for (cstring capPtr = caption; *capPtr != '\0'; ++capPtr) {
      // Remplace les occurrences de %SEED par la graine
      if (has_prefix(capPtr, "%SEED")) {
        bufPtr += sprintf(bufPtr, "%" PRIu64, Q->seed);
        capPtr += 4;
      } else {
        *bufPtr = *capPtr;
        ++bufPtr;
      }
    }
    *bufPtr = '\0';
    return strdup(buf);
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

    if (FORMAT.file == NULL) FORMAT.file = stdout;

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
      if(FORMAT.header) Header(Q, HEADER_BASE);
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
      GRAPH.GF = List2Graph(GL, GCONV_USE_GLOBAL_SUBGRAPH); // initialise GRAPH.GF
    }

    switch(FORMAT.format){
    case GG_F_SIMPLE:
      if(OUT.cpt>0 || GRAPH.NF<=0) out("\n"); // newline si fini avant la fin de ligne
      if(FORMAT.header) Header(Q, HEADER_EDGES);
      break;

    case GG_F_DOT:
      OutDotEnd(Q);
      break;

    case GG_F_NO:
      if(FORMAT.header && (Q->genProd & GENPROD_OUTPUT) != 0) Header(Q, HEADER_BASE | HEADER_EDGES);
      break;

    case GG_F_LIST:
      if(FORMAT.header) Header(Q, HEADER_BASE | HEADER_EDGES);
      PrintGraphList(GRAPH.GF);
      break;

    case GG_F_MATRIX:
    case GG_F_SMATRIX:
      if(FORMAT.header) Header(Q, HEADER_BASE | HEADER_EDGES);
      PrintGraphMatrix(GRAPH.GF);
      break;

    case GG_F_XY:{
      if(FORMAT.header) Header(Q, HEADER_BASE | HEADER_EDGES);
      char fmt[17]="%lf %lf\n"; // format d'affichage Q->xy->pos par défaut, soit 6 digits
      if(Q->xy==NULL) FatalError(GGERR_NO_COORDINATES_IN_GRAPH);
      out("%d\n",GRAPH.NF); // nombre de sommets final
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
        out(fmt,pos[x].x,pos[x].y);
      }
    } break;

    case GG_F_HTML:
      OutHtmlEnd(Q);
      break;

    default: assert(false); // aucun format n'échappe à QUERY_END
    }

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
        if (OUT.cpt > 0) out("%s ", OUT.termS);
        out("%s", VertexName(Q, i, false));
      }
      OUT.last = j; // si i=OUT.last, alors affiche -j ou ->j. Si j<0 alors OUT.last<0
      if (j >= 0) out("%s%s", OUT.edgeS, VertexName(Q, j, false));
      if (++OUT.cpt == FORMAT.width) {
        OUT.cpt = 0; OUT.last = -1;
        out("%s\n", OUT.termS);
      }
      break;

    case GG_F_HTML:
      out("  { from: %d, to: %d },\n", i, j);
      break;
    }
    break; // termine QUERY_ADJ

  }
}


static void GuessFormat(cstring filename)
/*
  Enregistre dans FORMAT.format et éventuellement VIEW.dot.format le format
  correspondant au nom de fichier donné, si le format défini est « auto ».
*/
{
  if (FORMAT.format == GG_F_AUTO) {
    cstring lastDot = strrchr(filename, '.');
    if (lastDot == NULL) {
      FORMAT.format = GG_F_SIMPLE;
    } else {
      char ext[strlen(lastDot)];
      strcpy(ext, lastDot + 1);
      for (char * c = ext; *c != '\0'; ++c) *c = tolower(*c);
      if (strcmp(ext, "txt") == 0 || strcmp(ext, "edges") == 0 || strcmp(ext, "gg") == 0) {
        FORMAT.format = GG_F_SIMPLE;
      } else if (strcmp(ext, "list") == 0) {
        FORMAT.format = GG_F_LIST;
      } else if (strcmp(ext, "mat") == 0) {
        FORMAT.format = GG_F_MATRIX;
      } else if (strcmp(ext, "smat") == 0) {
        FORMAT.format = GG_F_SMATRIX;
      } else if (strcmp(ext, "pos") == 0 || strcmp(ext, "xy") == 0) {
        FORMAT.format = GG_F_XY;
      } else if (strcmp(ext, "html") == 0 || strcmp(ext, "htm") == 0) {
        FORMAT.format = GG_F_HTML;
      } else {
        FORMAT.format = GG_F_DOT;
        VIEW.dot.format = strcmp(ext, "dot") == 0 || strcmp(ext, "gv") == 0 ? NULL : lastDot + 1;
      }
    }
  }
}


static void OutputWrapper(cstring filename, void (* outFunc)(void * arg), void * arg)
/*
  Lance la fonction outFunc() (paramètre) en ouvrant le fichier de chemin filename
  dans FORMAT.file (« - » pour la sortie standard).
*/
{
  int prevFormat = FORMAT.format;
  GuessFormat(filename);
  FORMAT.file = strcmp(filename, "-") == 0 ? stdout : fopen(filename, "wb");
  if (FORMAT.file == NULL) {
    FatalError(GGERR_CANNOT_WRITE_TO_FILE, filename);
  }
  outFunc(arg);
  if (FORMAT.file != NULL && FORMAT.file != stdout) {
    fclose(FORMAT.file);
    FORMAT.file = NULL;
  }
  FORMAT.format = prevFormat;
}

static void OutputGroup_Callback(query_group_t * QG)
/*
  Affiche les graphes du groupe QG, avec leurs identifiants. Les
  identifiants non définis sont remplacés par le premier identifiant
  libre dans le groupe.
*/
{
  if (FORMAT.format == GG_F_DOT || FORMAT.format == GG_F_HTML) {
    FatalError(GGERR_INVALID_FORMAT_FOR_OPTION, "-output-union-d");
  }
  bool usedIds[QG->n];
  memset(usedIds, 0, sizeof(usedIds));
  for (int i = 0; i < QG->n; ++i) {
    int id = QG->QG[i]->id;
    if (0 <= id && id < QG->n) usedIds[id] = true;
  }
  int id = 0;
  for (int i = 0; i < QG->n; ++i) {
    if (i > 0) {
      out("\n");
    }
    query * Q = QG->QG[i];
    if (Q->id < 0) {
      while (usedIds[id]) ++id;
      Q->id = id;
      ++id;
    }
    out("[%d] ", Q->id);
    ExecQuery(Q);
  }
  if (QG->n <= 0) {
    out("\n");
  }
}

static void OutputUnionD_Callback(query_group_t * QG)
/*
  Affiche les graphes du groupe QG, en décalant chaque fois les numéros de sommets
  pour obtenir une union disjointe de graphes.
*/
{
  if (FORMAT.format != GG_F_SIMPLE && FORMAT.format != GG_F_LIST) {
    FatalError(GGERR_INVALID_FORMAT_FOR_OPTION, "-output-union-d");
  }
  for (int i = 0; i < QG->n; ++i) {
    query * Q = QG->QG[i];
    ExecQuery(Q);
    FORMAT.shift += Q->n;
  }
  FORMAT.shift = 0;
  if (QG->n <= 0) {
    out("\n");
  }
}

void Output(cstring filename, query * Q)
{ OutputWrapper(filename, (void (* )(void *))&ExecQuery, Q); }

void OutputGroup(cstring filename, query_group_t QG)
{ OutputWrapper(filename, (void (* )(void *))&OutputGroup_Callback, &QG); }

void OutputUnionD(cstring filename, query_group_t QG)
{ OutputWrapper(filename, (void (* )(void *))&OutputUnionD_Callback, &QG); }
