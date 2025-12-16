#ifndef GENGRAPH_CLI_COMMON_H
#define GENGRAPH_CLI_COMMON_H


#include <gengraph/common.h>


/*
  Taille maximale de la pile des requêtes, de la pile des séparateurs de
  groupes et de la pile des tests. Les trois sont allouées statiquement
  et dépasser la taille est une erreur. On peut au besoin augmenter
  cette valeur. On pourrait également songer à faire de l'allocation
  dynamique.
*/
#define Q_STACK_LEN 256 // taille maximale de la pile des requêtes, de la pile (allouée statiquement)

typedef struct query query;

enum {
  GROUP_OPENING, // ouverture de groupe
  GROUP_CLOSING, // fermeture de groupe
};

typedef struct {
  int type; // valeur de l'énumération ci-dessus
  int pos; // position dans la pile de la requête avant laquelle se situe
} group_separator;

typedef struct {
  query * stack[Q_STACK_LEN]; // pile des graphes (ou des requêtes de graphes)
  int cur; // numéro de l'élément actuel (= taille de la pile, car à l'indice zéro il y a une sentinelle)

  group_separator groupSeps[Q_STACK_LEN]; // pile des séparateurs de groupes de graphes
  int grpCur; // numéro du dernier séparateur
} query_stack;

extern query_stack QSTACK;

// Déclare firstQ et nbQ, donnant les bornes du groupe actuellement ouvert
#define TOP_GROUP_BOUNDS(firstQ, nbQ) \
  int const firstQ = QSTACK.groups[QSTACK.grpCur].startPos, \
    nbQ = QSTACK.cur - firstQ + 1


// Réglages indépendants d'une requête spécifique
// (il n'y en a pas beaucoup ici, beaucoup plus dans GenGraph Formats)
typedef struct {
  int seedBits;  // nombre de bits utilisés pour les valeurs aléatoires (-seed-bits)
  bool htmlHelp; // aide HTML activée avec -html
} settings;

extern settings SETT;


#endif
