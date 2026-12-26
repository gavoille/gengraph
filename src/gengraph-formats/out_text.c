#include "out.h"
#include "format.h"
#include "color.h"
#include <gengraph/graph.h>
#include <gengraph/xy.h>
#include <gengraph/algos/algos.h>


static char const * VertexName(query * Q, int i)
/*
  Renvoie le nom d'un sommet, enregistré dans Q->name. En général, il
  s'agit du nom retourné par QueryName(). Mais dans le cas des formats
  graphiques, ce nom est le numéro du sommet.
*/
{
  switch (FORMAT.format) {
  case GG_F_DOT:
    sprintf(Q->name, "%d", i);
    break;
  case GG_F_TIKZ:
    sprintf(Q->name, "(%d)", i);
    break;
  default:
    QueryName(Q, i);
  }
  return Q->name;
}

static bool EdgeLabel(query * Q, int i, int a)
/*
  Renvoie vrai ssi il faut étiqueter l'arête i-j. L'étiquette à mettre
  sera stockée dans Q->name.
*/
{
  if (a < 0) {
    return false;
  }
  switch (FORMAT.eLabel.type) {
  case 1:
    Q->i = i;
    Q->a = a;
    return QueryCall(Q, E_NAME) == 0;
  case 2:
    if (Q->G == NULL || Q->G->W == NULL) {
      return false;
    }
    sprintf(Q->name, "%.*lf", FORMAT.eLabel.precision, Q->G->W[i][a]);
    return true;
  }
  return false;
}

static void OutAdjWithWidth(HM_OStream * stream, query * Q, int i, int j, int * cpt, int * lastV)
{
  if (i != *lastV) { // nécessité d'écrire i
    if (*cpt == 0) {
      hm_printf(stream, "%s", OUT.indentS);
    } else {
      hm_printf(stream, "%s ", OUT.termS);
    }
    hm_printf(stream, "%s", VertexName(Q, i));
  }
  *lastV = j; // écriture de j
  hm_printf(stream, "%s%s", OUT.edgeS, VertexName(Q, j));
  ++*cpt;
  if (*cpt == FORMAT.width) { // nécessité de revenir à la ligne
    hm_printf(stream, "%s\n", OUT.termS);
    *cpt = 0;
    *lastV = -1;
  }
}

static void OutAdj(HM_OStream * stream, query * Q, int i, int j, int a, int * cpt, int * lastV)
/*
  Écrit l'adjacence i-j ou i->j dans file, pour les formats d'arêtes.
  "a" doit être négatif, ou valoir la position de j dans G->L[i]. Pour
  *cpt et *lastV, voir leur déclaration dans OutEdges().
*/
{
  switch (FORMAT.format) {
  case GG_F_STANDARD:
    OutAdjWithWidth(stream, Q, i, j, cpt, lastV);
    break;

  case GG_F_DOT:
    if (COLOR.list) {
    } else if (EdgeLabel(Q, i, a)) {
      char label[GG_NAME_MAX];
      strcpy(label, Q->name);
      // deux printf distincts car les deux VertexName() utilisent Q->name
      hm_printf(stream, "%s%s%s", OUT.indentS, VertexName(Q, i), OUT.edgeS);
      hm_printf(stream, "%s [label=\"%s\"]%s\n", VertexName(Q, j), label, OUT.termS);
    } else {
      OutAdjWithWidth(stream, Q, i, j, cpt, lastV);
    }
    break;

  case GG_F_HTML:
    hm_printf(stream, "  { from: %d, to: %d },\n", i, j);
    break;

  case GG_F_TIKZ:
    if (EdgeLabel(Q, i, a)) {
      char label[GG_NAME_MAX];
      strcpy(label, Q->name);
      // deux printf distincts car les deux VertexName() utilisent Q->name
      hm_printf(stream, "%s%s%s", OUT.indentS, VertexName(Q, i), OUT.edgeS);
      hm_printf(stream, "[\"%s\" sloped] %s,\n", label, VertexName(Q, j));
    } else {
      OutAdjWithWidth(stream, Q, i, j, cpt, lastV);
    }
    break;

  case GG_F_GML:
    hm_printf(stream, "  edge [\n");
    hm_printf(stream, "    source %d\n", i);
    hm_printf(stream, "    target %d\n", j);
    hm_printf(stream, "  ]\n");
    break;

  case GG_F_GRAPHML:
    hm_printf(stream, "    <edge source=\"%d\" target=\"%d\"/>\n", i, j);
    break;

  case GG_F_TGF:
    hm_printf(stream, "%d %d\n", i, j);
    break;

  case GG_F_VRML:
    hm_printf(stream, "          %d, %d, -1,\n", i, j);
    break;
  }
}

static void OutIsol(HM_OStream * stream, query * Q, int i, int * cpt)
/*
  Écrit un sommet isolé (i) dans file, pour les formats simple et dot.
  *cpt est le compteur qui implique un retour à la ligne lorsqu'il
  atteint FORMAT.width.
*/
{
  if (*cpt > 0) hm_printf(stream, "%s ", OUT.termS);
  hm_printf(stream, "%s", VertexName(Q, i));
  ++*cpt;
  if (*cpt == FORMAT.width) {
    hm_printf(stream, "%s\n", OUT.termS);
    *cpt = 0;
  }
}

static void OutEdgesEnd(HM_OStream * stream, query * Q, bits_t * found, int * cpt)
/* Fin des fonctions OutEdges et OutEdgesFast. */
{
  if (FORMAT.format == GG_F_STANDARD || (FORMAT.format == GG_F_DOT && !COLOR.list)) {
    for (int i = 0; i < Q->n; ++i) { // affichage des sommets isolés
      if (!bit(found, i)) {
        OutIsol(stream, Q, i, cpt);
      }
    }
  }

  if (*cpt > 0) {
    hm_printf(stream, "%s\n", OUT.termS); // nouvelle ligne si fini avant la fin de ligne
  }

  free(found);
}

void OutEdgesFast(HM_OStream * stream, query * Q)
/*
  Écrit les arêtes du graphe de Q dans le fichier file, pour les formats
  textuels listant les arêtes uniformément. Mode -fast.
*/
{
  int cpt = 0, lastV = -1; // compteur d'arêtes par ligne, numéro du dernier sommet affiché
  NALLOC0(bits_t, found, bitnslots(Q->n)); // marque les sommets non isolés

  query_edge_data qeData = {};
  while (QueryEdge(Q, &qeData)) {
    int i = Q->i, j = Q->j; // car modifiés pour l'obtention du nom des sommets
    bit_on(found, i);
    bit_on(found, j);
    OutAdj(stream, Q, i, j, qeData.mode == QUERY_LIST ? qeData.a : -1, &cpt, &lastV);
  }

  OutEdgesEnd(stream, Q, found, &cpt);
}

void OutEdges(HM_OStream * stream, query * Q)
/*
  Écrit les arêtes du graphe de Q dans le fichier file, pour les formats
  textuels listant les arêtes uniformément. Mode non -fast.
*/
{
  int cpt = 0, lastV = -1; // compteur d'arêtes par ligne, numéro du dernier sommet affiché
  NALLOC0(bits_t, found, bitnslots(Q->n)); // marque les sommets non isolés

  for (int i = 0; i < Q->n; ++i) {
    for (int j = Q->directed ? 0 : i; j < Q->n; ++j) {
      QueryAdj(Q, i, j);
      for (int k = 0; k < Q->a; ++k) {
        bit_on(found, i);
        bit_on(found, j);
        OutAdj(stream, Q, i, j, -1, &cpt, &lastV);
      }
    }
  }

  OutEdgesEnd(stream, Q, found, &cpt);
}


void OutVertex(HM_OStream * stream, query * Q, int i)
/*
  Écrit dans le fichier file la liste des voisins du sommet i dans le
  graphe de la requête Q.
*/
{
  hm_printf(stream, "%s:", QueryName(Q, i));

  if (Q->fast) { // mode -fast
    QueryList(Q, i);
    for (int a = 0; a < Q->d; ++a) {
      hm_printf(stream, " %s", QueryName(Q, Q->L[a]));
    }
    hm_printf(stream, "\n");
    free(Q->L);

  } else { // mode normal
    for (int j = 0; j < Q->n; ++j) {
      QueryAdjOrdered(Q, i, j);
      QueryName(Q, j);
      for (int k = 0; k < Q->a; ++k) {
        hm_printf(stream, " %s", Q->name);
      }
    }
  }

  hm_printf(stream, "\n");
}

void OutList(HM_OStream * stream, query * Q)
/* Écrit dans le fichier file la liste d'adjacence de Q. */
{
  for (int i = 0; i < Q->n; ++i) {
    OutVertex(stream, Q, i);
  }
}


void OutMatrix(HM_OStream * stream, query * Q, bool smatrix)
/*
  Écrit dans le fichier file la matrice complète (ou triangulaire
  supérieure si smatrix=true) de Q.
*/
{
  for (int i = 0; i < Q->n; ++i) {
    for (int j = 0; j < Q->n; ++j) {
      if (smatrix && j < i) {
        hm_printf(stream, " ");
      } else {
        QueryAdjOrdered(Q, i, j);
        hm_printf(stream, Q->a > 9 ? "+" : "%d", Q->a);
      }
    }
    hm_printf(stream, "\n");
  }
}


void OutXY(HM_OStream * stream, query * Q)
/* Écrit dans le fichier file les coordonnées des sommets, pour le format XY. */
{
  if (Q->xy == NULL) {
    FatalError(GGERR_NOT_GEOMETRIC_GRAPH, "-format xy");
  }
  hm_printf(stream, "%d\n", Q->n); // nombre de sommets final
  point const * pos = Q->xy->pos;
  if (Q->xy->round >= DBL_DIG) { // par défaut vérifie si que coordonnées entières
    int i = 0;
    while (i < Q->n && pos[i].x == floor(pos[i].x) && pos[i].y == floor(pos[i].y)) {
      i++;
    }
    if (i == Q->n) {
      Q->xy->round = 0; // si que des coordonnées entières, on fait comme si Q->xy->round=0
    }
  }
  int r = Q->xy->round < DBL_DIG ? max(Q->xy->round, 0) : 6;
  for (int i = 0; i < Q->n; ++i) { // affiche les coordonnées avec r chiffres après la virgule
    hm_printf(stream, "%.*lf", r, pos[i].pos[0]);
    for (int d = 1; d < Q->xy->dim; ++d) {
      hm_printf(stream, " %.*lf", r, pos[i].pos[d]);
    }
    hm_printf(stream, "\n");
  }
}


void OutTgfInit(HM_OStream * stream, query * Q)
/* Début de la sortie du format TGF. */
{
  for (int i = 0; i < Q->n; ++i) {
    if (FORMAT.label.type != 0) {
      hm_printf(stream, "%d %s\n", i, QueryName(Q, i));
    } else {
      hm_printf(stream, "%d\n", i);
    }
  }
  hm_printf(stream, "#\n");
}
