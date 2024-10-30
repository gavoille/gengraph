#include "internal.h"
#include <gengraph/util/misc.h>
#include <gengraph/xy.h>
#include <gengraph/algos/algos.h>
#include <gengraph-cli/util.h>
#include <gengraph-cli/settings.h>


int * CountDegs(query * Q)
/* Compte les degrés des sommets du graphe de Q et les renvoie. */
{
  NALLOC0(int, d, Q->n);
  if (Q->genMode != GENMODE_FAST) { // mode -fast
    for (int i = 0; i < Q->n; ++i) {
      QueryList(Q, i);
      for (int a = 0; a < Q->d; ++a) {
        int j = Q->L[a];
        if (Q->directed || i <= j) {
          ++d[i];
          ++d[j];
        }
      }
    }

  } else { // mode normal
    for (int i = 0; i < Q->n; ++i) {
      for (int j = Q->directed ? 0 : i; j < Q->n; ++j) {
        if (QueryAdj(Q, i, j)) {
          ++d[i];
          ++d[j];
        }
      }
    }
  }
  return d;
}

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
  struct vsize_deg_info sizeInfo = { .minDeg = info.minDeg, .smin = OUT.vSize };
  sizeInfo.alpha = info.maxDeg == info.minDeg ? 0. :
      sizeInfo.smin * (VSIZEK - 1.) / (info.maxDeg - info.minDeg);
  return sizeInfo;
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


void Header(FILE * file, query * Q, int flags, cstring prefix, int * d)
/*
  Affiche un préambule pour la requête Q dans le fichier file. Les
  éléments du préambule sont déterminés par flags. Chaque ligne est
  préfixée par prefix.
*/
{
  // affichage de la date, nom du graphe, ligne de commande et de n
  if (flags & HEADER_BASE) {
    fprintf(file, "%s\n", prefix);
    fprintf(file, "%s %s\n", prefix, CurDateTimeStr());
    fprintf(file, "%s %s\n", prefix, GetInvocationCmd().s);
    fprintf(file, "%s main seed: %" PRIu64 "\n", prefix, SETT.seed);
    fprintf(file, "%s query seeds: ", prefix);
    PrintSeeds(Q, file);
    fprintf(file, "\n");
    fprintf(file, "%s n=%d", prefix, Q->n);
  }

  // affichage du nombre d'arêtes, maxdeg et mindeg
  if (flags & HEADER_EDGES) {
    struct deg_info info = ComputeDegInfo(Q->n, d);
    if (!(flags & HEADER_BASE)) fprintf(file, "%s\n%s", prefix, prefix);
    fprintf(file, " m=%ld", info.nbEdges);
    fprintf(file, " maxdeg=%d", info.maxDeg);
    fprintf(file, " mindeg=%d", info.minDeg);
  }

  if (flags != 0) fprintf(file, "\n%s\n", prefix);
}


fixed_str FormatCaption(query * Q, cstring caption)
/* Renvoie la légende formatée. La chaîne renvoyée est à désallouer. */
{
    fixed_str buf;
    string bufPtr = buf.s;
    for (cstring capPtr = caption; *capPtr != '\0'; ++capPtr) {
      // Remplace les occurrences de %SEED% par la graine
      if (has_prefix(capPtr, "%SEED%")) {
        bufPtr += sprintf(bufPtr, "%" PRIu64, SETT.seed);
        capPtr += lit_strlen("%SEED%") - 1;
      } else {
        *bufPtr = *capPtr;
        ++bufPtr;
      }
    }
    *bufPtr = '\0';
    return buf;
}
