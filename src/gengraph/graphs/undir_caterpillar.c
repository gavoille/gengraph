#include "common.h"
#include "../comput/misc.h"


int caterpillar(query * Q)
/* Utilise rep[i][0]. */
{
  if (Q->code == QUERY_INIT) {
    SET_n(Q->param.i[0]);
    NEW_REP(Q, 1, rep);
    NALLOC(bits_t, inPathBits, bitnslots(Q->n)); // bit à 1 : dans le chemin ; bit à 0 : pas dans le chemin
    int i, j;
    do {
      /*
        Si deux listes de n-3 bits sont symétriques, alors elles génèreraient des graphes isomorphes.
        Le graphe d'une liste symétrique avec elle-même apparaîtrait donc deux fois moins souvent que les autres.
        Pour éviter cela, on n'accepte pas les listes de bits qui apparaissent après leur symétrique
        dans l'ordre lexicographique.
      */
      i = 2, j = Q->n - 2; // positions à gauche et à droite
      int nextIRandom = 0, nextJRandom = j - j % BITS_PER_SLOT + BITS_PER_SLOT - 1;
      do {
        if (i >= nextIRandom) {
          inPathBits[bitslot(i)] = RAND_r(&Q->rng); // on ne génère les bits aléatoires qu'au besoin
          nextIRandom += BITS_PER_SLOT;             // (malheureusement, cette idée complexifie énormément le code)
        }
        if (j <= nextJRandom) {
          if (j >= nextIRandom) inPathBits[bitslot(j)] = RAND_r(&Q->rng);
          nextJRandom -= BITS_PER_SLOT;
        }
        // on s'arrête soit au prochain besoin de génération aléatoire soit au centre
        int endI = i + min(min(nextIRandom - i, j - nextJRandom), (j - i + 1) / 2);
        while (i < endI) {
          if (bit(inPathBits, i) != bit(inPathBits, j)) goto symmetry_end;
          ++i, --j;
        }
      } while (i < j);
      symmetry_end: ; // on arrive généralement très vite ici
    } while (i < j && bit(inPathBits, i) > bit(inPathBits, j));
    for (int slotNum = bitslot(i) + 1, endSlotNum = bitslot(j); slotNum < endSlotNum; ++slotNum) {
      inPathBits[slotNum] = RAND_r(&Q->rng); // on finit de générer les valeurs aléatoires
    }
    bit_on(inPathBits, 0); // les valeurs des premier, deuxième et dernier sommets sont forcées
    bit_off(inPathBits, 1);
    bit_off(inPathBits, Q->n - 1);
    int lastInPath = -1;
    for (i = 0; i < Q->n; ++i) {
      rep[i][0] = lastInPath;
      if (bit(inPathBits, i)) lastInPath = i;
    }
    free(inPathBits);
    return 0;
  }

  return graphaux_rep(Q, Q->data);
}
