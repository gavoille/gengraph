#include "out.h"
#include "format.h"
#include <gengraph/comput/misc.h>
#include <gengraph/xy.h>
#include <gengraph/algos/algos.h>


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


static bool PrintGraphNameAux(HM_OStream * stream, query * Q, int code, bool seed)
/*
  Fonction récursive auxiliaire de la fonction PrintGraphName()
  ci-dessous.

  - code == 1 : parenthèse requise devant.
  - code == 2 : virgule requise devant.

  Renvoie vrai si une écriture a été faite (ce qui requiert de fermer la
  parenthèse ou de rajouter une virgule).
*/
{
  if (Q->methods == stored && Q->param.QLen == 1) {
    return PrintGraphNameAux(stream, Q->param.Q[0], code, seed);
  }

  bool hasChild = false;
  if (!Q->inheritedSeed) {
    if (code == 1) {
      hm_printf(stream, "(");
    } else if (code == 2) {
      hm_printf(stream, ", ");
    }
    hm_printf(stream, "%s", Q->gName);
    if (seed) {
      hm_printf(stream, ":%" PRIu64, Q->seed);
    }
  }
  int subCode = 1;
  for (size_t i = 0; i < Q->param.QLen; ++i) {
    if (PrintGraphNameAux(stream, Q->param.Q[i], subCode, seed)) {
      hasChild = true;
      subCode = 2;
    }
  }
  if (!Q->inheritedSeed && hasChild) {
    hm_printf(stream, ")");
  }
  return !Q->inheritedSeed || hasChild;
}

void PrintGraphName(HM_OStream * stream, query * Q, bool seed)
/*
  Affiche récursivement les noms de Q et de ses sous-requêtes, en
  affichant les graines si seed est vrai. Les sous-requêtes dont les
  graines sont héritées sont sautées.
*/
{ PrintGraphNameAux(stream, Q, 0, seed); }


char const * CurDateTimeStr(void)
/*
  Renvoie la date et l'heure actuelles sous forme de chaîne de
  caractères. Il ne faut pas faire de free() sur le pointeur retourné.
*/
{
  static char date[32];
  int written = strftime(date, array_len(date),
      "%d/%m/%Y - %H:%M:%S", localtime(&(time_t){ time(NULL) }));
  if (written == 0) date[0] = '\0';
  return date;
}


void Header(HM_OStream * stream, query * Q, char const * prefix, int d[Q->n])
/*
  Affiche un préambule pour la requête Q dans le fichier file, si le
  booléen FORMAT.header est à vrai. Chaque ligne est commencée par
  prefix suivi d'une espace. d doit contenir les degrés du graphe.
*/
{
  if (!FORMAT.header) {
    return;
  }

  bool surroundings = strcmp(prefix, " ") != 0;
  if (surroundings) {
    hm_printf(stream, "%s\n", prefix);
  }

  // affichage de la date, de la ligne de commande et des graines avec le nom du graphe
  hm_printf(stream, "%s %s\n", prefix, CurDateTimeStr());
  if (FORMAT.printCmd != NULL) {
    hm_printf(stream, "%s ", prefix);
    FORMAT.printCmd(stream);
    hm_printf(stream, "\n");
  }
  hm_printf(stream, "%s main seed: %" PRIu64 "\n", prefix, FORMAT.mainSeed);
  hm_printf(stream, "%s query seeds: ", prefix);
  PrintGraphName(stream, Q, true);
  hm_printf(stream, "\n");

  // affichage de n, du nombre d'arêtes, de maxdeg et de mindeg
  struct deg_info info = ComputeDegInfo(Q->n, d);
  hm_printf(stream, "%s n=%d", prefix, Q->n);
  hm_printf(stream, " m=%ld", info.nbEdges);
  hm_printf(stream, " maxdeg=%d", info.maxDeg);
  hm_printf(stream, " mindeg=%d\n", info.minDeg);

  if (surroundings) {
    hm_printf(stream, "%s\n", prefix);
  }
}


fixed_str FormatCaption(query * Q, char const * caption)
/* Renvoie la légende formatée. La chaîne renvoyée est à désallouer. */
{
    (void)Q;
    fixed_str buf;
    char * bufPtr = buf.s;
    for (char const * capPtr = caption; *capPtr != '\0'; ++capPtr) {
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


void ComputePixelsScales(query * Q, double autoSize, double * xScale, double * yScale)
/*
  Calcule une l'échelle pour des coordonnées dont l'unité est le pixel.
  Si VIEW.scale="auto", on met les sommets dans une boîte de taille
  autoSize×autoSize.
*/
{
  if (VIEW.scale == NULL || Q->xy == NULL || Q->xy->pos == NULL) {
    *xScale = *yScale = 1.;
  } else if (strcmp(VIEW.scale, "auto") == 0) {
    *xScale = autoSize / (Q->xy->bbox.xMax - Q->xy->bbox.xMin);
    *yScale = autoSize / (Q->xy->bbox.yMax - Q->xy->bbox.yMin);
  } else {
    int nbValues = sscanf(VIEW.scale, "%lf ,%lf", xScale, yScale);
    if (nbValues == 1) {
      *yScale = *xScale;
    }
  }
}
