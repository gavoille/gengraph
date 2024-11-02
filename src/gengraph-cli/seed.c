#include "seed.h"
#include "settings.h"
#include <gengraph-formats/format.h>


void InitMainSeed(void)
/* Initialise le générateur d'aléatoire principal et sa graine. */
{
  uint64_t mask = SETT.seedBits >= 64 ? -1 : ((uint64_t)1 << SETT.seedBits) - 1; // masque des bits à conserver dans la graine
  FORMAT.mainSeed = ((uint64_t)arc4random() << 32 | arc4random()) & mask; // initialisation vraiment aléatoire
  pcg32_srandom(0, FORMAT.mainSeed); // arguments : position dans la séquence aléatoire, numéro de séquence
}


static void InitQuerySubSeedsAux(query * Q, pcg32_random_t * rng)
/*
  Fonction récursive pour initialiser les graines héritées. Chaque requête dont la graine
  n'est pas héritée fait barrage à la propagation de l'héritage de graine.
*/
{
  if (!Q->inheritedSeed) return;
  Q->seed = RAND64_r(rng);
  pcg32_srandom_r(&Q->rng, 0, Q->seed);
  pcg32_srandom_r(&Q->auxRng, 0, -Q->seed);
  for (size_t i = 0; i < Q->param.QLen; ++i) {
    InitQuerySubSeedsAux(Q->param.Q[i], &Q->auxRng);
  }
}

void InitQuerySubSeeds(query * Q)
/* Utilise Q->seed pour générer des graines pour les sous-requêtes dont la graine est héritée. */
{
  pcg32_srandom_r(&Q->rng, 0, Q->seed); // arguments : position dans la séquence aléatoire, numéro de séquence
  pcg32_srandom_r(&Q->auxRng, 0, -Q->seed);
  for (size_t i = 0; i < Q->param.QLen; ++i) {
    InitQuerySubSeedsAux(Q->param.Q[i], &Q->auxRng);
  }
}

void InitQuerySeeds(query * Q)
/* Initialise les générateurs d'aléatoire d'une requête et de ses sous-requêtes. */
{
  if (Q == NULL) return;
  Q->inheritedSeed = false;
  uint64_t mask = SETT.seedBits >= 64 ? -1 : ((uint64_t)1 << SETT.seedBits) - 1; // masque des bits à conserver dans la graine
  Q->seed = RAND64() & mask;
  InitQuerySubSeeds(Q);
}
