#include "internal.h"
#include <gengraph/util/misc.h>
#include <gengraph/xy.h>
#include <gengraph/algos/algos.h>
#include <gengraph-cli/util.h>


struct deg_info ComputeDegInfo(int n, int * d)
/*
  Calcule le degré min, le degré max et le nombre d'arêtes correspondant
  aux degrés enregistrés dans d, pour n sommets.
*/
{
  struct deg_info info = { .minDeg = n <= 0 ? 0 : INT_MAX };
  for (int i = 0; i < n; ++i) {
    info.maxDeg = max(info.maxDeg, d[i]);
    info.minDeg = min(info.minDeg, d[i]);
    info.nbEdges += d[i];
  }
  info.nbEdges >>= 1;
  return info;
}

struct vsize_deg_info GetInfoForDegVSize(int n, int *d)
{
  struct deg_info info = ComputeDegInfo(n, d);
  struct vsize_deg_info sizeInfo = { .minDeg = info.minDeg, .minSize = OUT.vSize };
  sizeInfo.stepSize = info.maxDeg == info.minDeg ? 0. :
      sizeInfo.minSize * (VSIZEK - 1.) / (info.maxDeg - info.minDeg);
  return sizeInfo;
}


static bool PrintSeedsAux(query * Q, FILE * file, int code)
/*
  Fonction récursive auxiliaire de la fonction PrintSeeds() ci-dessous.

  - code == 1 : parenthèse requise devant.
  - code == 2 : virgule requise devant.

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


void Header(FILE * file, query * Q, int flags, cstring prefix, int * d)
/*
  Affiche un préambule pour la requête Q dans le fichier file. Les
  éléments du préambule sont déterminés par flags. Chaque ligne est
  préfixée par prefix.
*/
{
  bool surroundings = flags != 0 && strcmp(prefix, " ") != 0;
  if (surroundings) {
    fprintf(file, "%s\n", prefix);
  }

  // affichage de la date, nom du graphe, ligne de commande et de n
  if ((flags & HEADER_BASE) == HEADER_BASE) {
    fprintf(file, "%s %s\n", prefix, CurDateTimeStr());
    fprintf(file, "%s %s\n", prefix, GetInvocationCmd().s);
    fprintf(file, "%s main seed: %" PRIu64 "\n", prefix, FORMAT.mainSeed);
    fprintf(file, "%s query seeds: ", prefix);
    PrintSeeds(Q, file);
    fprintf(file, "\n");
    fprintf(file, "%s n=%d", prefix, Q->n);
  }

  // affichage du nombre d'arêtes, maxdeg et mindeg
  if ((flags & HEADER_EDGES) == HEADER_EDGES) {
    struct deg_info info = ComputeDegInfo(Q->n, d);
    if ((flags & HEADER_BASE) != HEADER_BASE) {
      fprintf(file, "%s", prefix);
    }
    fprintf(file, " m=%ld", info.nbEdges);
    fprintf(file, " maxdeg=%d", info.maxDeg);
    fprintf(file, " mindeg=%d", info.minDeg);
  }

  if (flags != 0) {
    fprintf(file, "\n");
    if (surroundings) {
      fprintf(file, "%s\n", prefix);
    }
  }
}


fixed_str FormatCaption(query * Q, cstring caption)
/* Renvoie la légende formatée. La chaîne renvoyée est à désallouer. */
{
    fixed_str buf;
    string bufPtr = buf.s;
    for (cstring capPtr = caption; *capPtr != '\0'; ++capPtr) {
      // Remplace les occurrences de %SEED% par la graine
      if (has_prefix(capPtr, "%SEED%")) {
        bufPtr += sprintf(bufPtr, "%" PRIu64, FORMAT.mainSeed);
        capPtr += lit_strlen("%SEED%") - 1;
      } else {
        *bufPtr = *capPtr;
        ++bufPtr;
      }
    }
    *bufPtr = '\0';
    return buf;
}


void ComputePixelsScales(query * Q, double * xScale, double * yScale)
/*
  Calcule une l'échelle pour des coordonnées dont l'unité est le pixel.
  Si VIEW.scale="auto", on met les sommets dans une boîte de taille
  500×500.
*/
{
  if (VIEW.scale == NULL || Q->xy == NULL || Q->xy->pos == NULL) {
    *xScale = *yScale = 1.;
  } else if (strcmp(VIEW.scale, "auto") == 0) {
    *xScale = 500. / (Q->xy->bbox.xMax - Q->xy->bbox.xMin);
    *yScale = 500. / (Q->xy->bbox.yMax - Q->xy->bbox.yMin);
  } else {
    int nbValues = sscanf(VIEW.scale, "%lf ,%lf", xScale, yScale);
    if (nbValues == 1) {
      *yScale = *xScale;
    }
  }
}
