#include "common.h"
#include "gengraph/selectors.h"
#include <gengraph/graph.h>
#include <gengraph/graphs/graphs.h>
#include <gengraph-cli/util.h>
#include <gengraph-formats/format.h>


query_stack QSTACK = { .cur = -1, .grpCur = -1 };

settings SETT = { .seedBits = 64 };


void InitTest(cstring title)
/*
  Fait la même initialisation que le main() de gengraph-cli/main.c, puis
  affiche un entête.
*/
{
  InitLibraries();

  TopChrono(0); // initialise tous les chronomètres internes

  InitMainSeed();

  printf("Test %s... Seed: %" PRIu64 "\n", title, FORMAT.mainSeed);
}


void DeinitTest(void)
/* Ne fait plus rien actuellement. */
{}


void ChangeMainSeed(uint64_t seed)
/* Appeler cette fonction au début d'un test pour fixer la graine. */
{
  FORMAT.mainSeed = seed;
  pcg32_srandom(0, FORMAT.mainSeed); // arguments : position dans la séquence aléatoire, numéro de séquence
}


void ClearStacks(void)
/* Vide les piles de requêtes et de séparateurs de groupes. */
{
  while (QSTACK.cur >= 0) {
    free_query(QSTACK.stack[QSTACK.cur]);
    --QSTACK.cur;
  }
  QSTACK.grpCur = -1;
}


fixed_str ChangeFilename(char const * origPath, char const * newFilename)
/*
  Fournit une chaine correspondant à origPath où le nom de fichier est
  remplacé par newFilename.
*/
{
  char const * lastSlash = strrchr(origPath, '/');
  int filenamePos = lastSlash == NULL ? 0 : lastSlash + 1 - origPath;
  fixed_str path;
  sprintf(path.s, "%.*s%s", filenamePos, origPath, newFilename);
  return path;
}


void PrintQueryParam(query * Q, int indent)
/* Affiche récursivement le contenu de Q->param. */
{
  printf("%*sseed: %" PRIu64 "\n", indent, "", Q->seed);
  if (Q->param.iLen > 0) {
    printf("%*sparam.i[%zu]:", indent, "", Q->param.iLen);
    for (size_t i = 0; i < Q->param.iLen; ++i) {
      printf(" %d", Q->param.i[i]);
    }
    printf("\n");
  }
  if (Q->param.dLen > 0) {
    printf("%*sparam.d[%zu]:", indent, "", Q->param.dLen);
    for (size_t i = 0; i < Q->param.dLen; ++i) {
      printf(" %lf", Q->param.d[i]);
    }
    printf("\n");
  }
  if (Q->param.sLen > 0) {
    printf("%*sparam.s[%zu]:", indent, "", Q->param.sLen);
    for (size_t i = 0; i < Q->param.sLen; ++i) {
      printf(" s[%zu]=\"%s\"", i, Q->param.s[i]);
    }
    printf("\n");
  }
  if (Q->param.QLen > 0) {
    printf("%*sparam.Q[%zu]:\n", indent, "", Q->param.QLen);
    for (size_t i = 0; i < Q->param.QLen; ++i) {
      printf("%*s  Q[%zu]:\n", indent, "", i);
      PrintQueryParam(Q->param.Q[i], indent + 4);
    }
  }
  if (Q->param.sel != NULL) {
    printf("%*sparam.sel: %s\n", indent, "", IntSelDesc(Q->param.sel).s);
  }
  if (Q->param.is != NULL) {
    printf("%*sparam.is\n", indent, "");
  }
}

void PrintCommandData(command_data * C, int indent)
/* Affiche récursivement le contenu de C->param. INCOMPLET. */
{
  if (C->param.iLen > 0) {
    printf("%*sparam.i[%zu]:", indent, "", C->param.iLen);
    for (size_t i = 0; i < C->param.iLen; ++i) {
      printf(" %d", C->param.i[i]);
    }
    printf("\n");
  }
  if (C->param.dLen > 0) {
    printf("%*sparam.d[%zu]:", indent, "", C->param.dLen);
    for (size_t i = 0; i < C->param.dLen; ++i) {
      printf(" %lf", C->param.d[i]);
    }
    printf("\n");
  }
  if (C->param.sLen > 0) {
    printf("%*sparam.s[%zu]:", indent, "", C->param.sLen);
    for (size_t i = 0; i < C->param.sLen; ++i) {
      printf(" s[%zu]=\"%s\"", i, C->param.s[i]);
    }
    printf("\n");
  }
  if (C->param.QLen > 0) {
    printf("%*sparam.Q[%zu]:\n", indent, "", C->param.QLen);
    for (size_t i = 0; i < C->param.QLen; ++i) {
      printf("%*s  Q[%zu]:\n", indent, "", i);
      PrintQueryParam(C->param.Q[i], indent + 4);
    }
  }
  if (C->param.sel != NULL) {
    printf("%*sparam.sel: %s\n", indent, "", IntSelDesc(C->param.sel).s);
  }
  if (C->param.is != NULL) {
    printf("%*sparam.is\n", indent, "");
  }
}
