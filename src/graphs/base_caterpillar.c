#include "common.h"
#include "../graph_adjacency.h"


int caterpillar(query* Q)
/*
  Utilise Q->rep[i][0].
*/
{
  switch(Q->code){

  case QUERY_END:
    free_graph(Q->G); Q->G=NULL;
    return free_rep(Q);

  case QUERY_ADJ:
    return adjacency_rep(Q);

  case QUERY_GRAPH:
    return graph_rep(Q);

  case QUERY_INIT:{
    SET_n(Q->param[0]);
    Q->k = 1;
    ALLOC2(Q->rep, Q->n, Q->k);
    NALLOCZ(bits_t, inPathBits, BITNSLOTS(Q->n), 0);
    // bit à 1 : dans le chemin ; bit à 0 : pas dans le chemin
    inPathBits[0] = random(); // pour caterpillar 4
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
      bool isSymmetric = true;
      while (i < j && isSymmetric) {
        if (i >= nextIRandom) {
          inPathBits[i / BITS_PER_SLOT] = random(); // on ne génère les bits aléatoires qu'au besoin
          nextIRandom += BITS_PER_SLOT;             // on aura rarement besoin de plus d'un tour de cette boucle
        }
        if (j <= nextJRandom) {
          inPathBits[j / BITS_PER_SLOT] = random();
          nextJRandom -= BITS_PER_SLOT;
        }
        while (i < nextIRandom && j > nextJRandom && i < j) {
          if (BITTEST(inPathBits, i) != BITTEST(inPathBits, j)) {
            isSymmetric = false;
            break;
          }
          ++i, --j;
        }
      }
    } while (i < j && BITTEST(inPathBits, i) > BITTEST(inPathBits, j));
    for (int slotNum = i / BITS_PER_SLOT + 1, endSlotNum = (j - 1) / BITS_PER_SLOT; slotNum < endSlotNum; ++slotNum) {
      inPathBits[slotNum] = random();
    }
    BITSET(inPathBits, 0); // les valeurs des premier, deuxième et dernier sommet sont forcées
    BITCLEAR(inPathBits, 1);
    BITCLEAR(inPathBits, Q->n - 1);
    int lastInPath = -1;
    for (i = 0; i < Q->n; ++i) {
      Q->rep[i][0] = lastInPath;
      if (BITTEST(inPathBits, i)) lastInPath = i;
    }
    return 0;
  }

  }

  return 1;
}
