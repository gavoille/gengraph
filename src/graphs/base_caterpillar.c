#include "common.h"
#include "../graph_adjacency.h"


#undef BITS_PER_SLOT
#define BITS_PER_SLOT 31 // random() renvoie 31 bits aléatoires


int caterpillar(query * Q)
/*
  Utilise Q->rep[i][0].
*/
{
  switch (Q->code) {

  case QUERY_END:
    free_graph(Q->G); Q->G=NULL;
    return free_rep(Q);

  case QUERY_ADJ:
    return adjacency_rep(Q);

  case QUERY_GRAPH:
    return graph_rep(Q);

  case QUERY_INIT: {
    SET_n(Q->param[0]);
    Q->k = 1;
    ALLOC2(Q->rep, Q->n, Q->k);
    NALLOCZ(bits_t, inPathBits, BITNSLOTS(Q->n), 0); // bit à 1 : dans le chemin ; bit à 0 : pas dans le chemin
    int i, j;
    do {
      /*
        Si deux listes de n-3 bits sont symétriques, alors elles génèreraient des graphes isomorphes.
        Le graphe d'une liste symétrique avec elle-même apparaîtrait donc deux fois moins souvent que les autres.
        Pour éviter cela, on n'accepte pas les listes de bits qui apparaissent après leur symétrique
        dans l'ordre lexicographique.
      */
      i = 2, j = Q->n - 2;
      int nextIRandom = 0, nextJRandom = j - j % BITS_PER_SLOT + BITS_PER_SLOT - 1;
      do {
        if (i >= nextIRandom) {
          inPathBits[BITSLOT(i)] = random(); // on ne génère les bits aléatoires qu'au besoin
          nextIRandom += BITS_PER_SLOT;      // (malheureusement, cette idée complexifie énormément le code)
        }
        if (j <= nextJRandom) {
          if (j >= nextIRandom) inPathBits[BITSLOT(j)] = random();
          nextJRandom -= BITS_PER_SLOT;
        }
        // on s'arrête soit au prochain besoin de génération aléatoire soit au centre
        int endI = i + min(min(nextIRandom - i, j - nextJRandom), (j - i + 1) / 2);
        while (i < endI) {
          if (BITTEST(inPathBits, i) != BITTEST(inPathBits, j)) goto symmetry_end;
          ++i, --j;
        }
      } while (i < j);
      symmetry_end: ; // on arrive généralement très vite ici
    } while (i < j && BITTEST(inPathBits, i) > BITTEST(inPathBits, j));
    for (int slotNum = BITSLOT(i) + 1, endSlotNum = BITSLOT(j); slotNum < endSlotNum; ++slotNum) {
      inPathBits[slotNum] = random(); // on finit de générer les valeurs aléatoires
    }
    BITSET(inPathBits, 0); // les valeurs des premier, deuxième et dernier sommets sont forcées
    BITCLEAR(inPathBits, 1);
    BITCLEAR(inPathBits, Q->n - 1);
    int lastInPath = -1;
    for (i = 0; i < Q->n; ++i) {
      Q->rep[i][0] = lastInPath;
      if (BITTEST(inPathBits, i)) lastInPath = i;
    }
    free(inPathBits);
    return 0;
  }

  }

  return 1;
}
