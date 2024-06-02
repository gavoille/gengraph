#ifndef GENGRAPH_CLI_COMMON_H
#define GENGRAPH_CLI_COMMON_H


#include <gengraph/common.h>


#define CMDMAX 1024 // taille du tampon pour les outils interactifs

typedef struct {
  char s[CMDMAX];
} cmd_string;


#define Q_STACK_LEN 256 // taille maximale de la pile de requêtes (allouée statiquement)

typedef struct query query;

typedef struct {
  query * stack[Q_STACK_LEN]; // pile des graphes (ou des requêtes de graphes)
  int cur; // numéro de l'élément actuel (= taille de la pile, car zéro n'est pas utilisé)

  int grpSeps[Q_STACK_LEN]; // pile des positions des séparateurs de groupes de graphes
  int grpCur; // numéro du groupe en cours (= nombre de groupes dans la pile)
} query_stack;

extern query_stack QSTACK;

// Déclare firstQ et nbQ, donnant les bornes du groupe au sommet de la pile
#define TOP_GROUP_BOUNDS(firstQ, nbQ) \
  int const firstQ = QSTACK.grpSeps[QSTACK.grpCur], nbQ = QSTACK.cur - firstQ + 1

inline void PopQStackGroup(void)
/*
  Supprime le dernier séparateur de groupe et place le sommet de la pile juste avant.
  Le premier séparateur (fixé à la position 1) est toujours conservé.
*/
{
  QSTACK.cur = QSTACK.grpSeps[QSTACK.grpCur] - 1;
  if (QSTACK.grpCur > 0) {
    --QSTACK.grpCur;
  }
}


#endif
