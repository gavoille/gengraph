#ifndef GENGRAPH_CLI_COMMON_H
#define GENGRAPH_CLI_COMMON_H


#include <gengraph/common.h>


#define CMDMAX 1024 // taille du tampon pour les outils interactifs

typedef struct {
  char s[CMDMAX];
} cmd_string;


#define Q_STACK_LEN 256 // taille maximale de la pile de requêtes (allouée statiquement)

typedef struct query query;

enum {
  GROUP_NONE, // ce n'est pas un groupe, c'est hors de tout groupe
  GROUP_OPEN, // le groupe est encore ouvert
  GROUP_CLOSED, // le groupe a été fermé
};

typedef struct {
  int startPos; // position dans la pile de la première requête du groupe
  int state; // valeur de l'énumération ci-dessus
} group_info;

typedef struct {
  query * stack[Q_STACK_LEN]; // pile des graphes (ou des requêtes de graphes)
  int cur; // numéro de l'élément actuel (= taille de la pile, car zéro n'est pas utilisé)

  group_info groups[Q_STACK_LEN]; // pile des groupes de graphes
  int grpCur; // numéro du groupe en cours (= nombre de groupes dans la pile)
} query_stack;

extern query_stack QSTACK;

// Déclare firstQ et nbQ, donnant les bornes du groupe au sommet de la pile
#define TOP_GROUP_BOUNDS(firstQ, nbQ) \
  int const firstQ = QSTACK.groups[QSTACK.grpCur].startPos, \
    nbQ = QSTACK.cur - firstQ + 1

inline void PopQStackGroup(void)
/*
  Supprime le dernier groupe et place le sommet de la pile juste avant.
  Le premier séparateur (fixé à la position 1) est toujours conservé.
*/
{
  QSTACK.cur = QSTACK.groups[QSTACK.grpCur].startPos - 1;
  if (QSTACK.grpCur > 0) {
    --QSTACK.grpCur;
  }
}

inline void PopQStackEmptyNonGroup(void)
/*
  Supprime le non-groupe vide qui se trouve au sommet de la pile, s'il
  y en a un.
*/
{
  if (QSTACK.grpCur > 0 &&
    QSTACK.groups[QSTACK.grpCur].startPos > QSTACK.cur &&
    QSTACK.groups[QSTACK.grpCur].state == GROUP_NONE) {
    --QSTACK.grpCur;
  }
}


#endif
