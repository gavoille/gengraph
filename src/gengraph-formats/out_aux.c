#include "out.h"
#include "format.h"
#include <gengraph/util/misc.h>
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


static bool PrintGraphNameAux(FILE * file, query * Q, int code, bool seed)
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
    return PrintGraphNameAux(file, Q->param.Q[0], code, seed);
  }

  bool hasChild = false;
  if (!Q->inheritedSeed) {
    if (code == 1) {
      fprintf(file, "(");
    } else if (code == 2) {
      fprintf(file, ", ");
    }
    fprintf(file, "%s%s", Q->gType, Q->gName);
    if (seed) {
      fprintf(file, ":%" PRIu64, Q->seed);
    }
  }
  int subCode = 1;
  for (size_t i = 0; i < Q->param.QLen; ++i) {
    if (PrintGraphNameAux(file, Q->param.Q[i], subCode, seed)) {
      hasChild = true;
      subCode = 2;
    }
  }
  if (!Q->inheritedSeed && hasChild) {
    fprintf(file, ")");
  }
  return !Q->inheritedSeed || hasChild;
}

void PrintGraphName(FILE * file, query * Q, bool seed)
/*
  Affiche récursivement les noms de Q et de ses sous-requêtes, en
  affichant les graines si seed est vrai. Les sous-requêtes dont les
  graines sont héritées sont sautées.
*/
{ PrintGraphNameAux(file, Q, 0, seed); }


cstring CurDateTimeStr(void)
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


void Header(FILE * file, query * Q, cstring prefix, int d[Q->n])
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
    fprintf(file, "%s\n", prefix);
  }

  // affichage de la date, de la ligne de commande et des graines avec le nom du graphe
  fprintf(file, "%s %s\n", prefix, CurDateTimeStr());
  if (FORMAT.printCmd != NULL) {
    fprintf(file, "%s ", prefix);
    FORMAT.printCmd(file);
    fprintf(file, "\n");
  }
  fprintf(file, "%s main seed: %" PRIu64 "\n", prefix, FORMAT.mainSeed);
  fprintf(file, "%s query seeds: ", prefix);
  PrintGraphName(file, Q, true);
  fprintf(file, "\n");

  // affichage de n, du nombre d'arêtes, de maxdeg et de mindeg
  struct deg_info info = ComputeDegInfo(Q->n, d);
  fprintf(file, "%s n=%d", prefix, Q->n);
  fprintf(file, " m=%ld", info.nbEdges);
  fprintf(file, " maxdeg=%d", info.maxDeg);
  fprintf(file, " mindeg=%d\n", info.minDeg);

  if (surroundings) {
    fprintf(file, "%s\n", prefix);
  }
}


fixed_str FormatCaption(query * Q, cstring caption)
/* Renvoie la légende formatée. La chaîne renvoyée est à désallouer. */
{
    (void)Q;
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
