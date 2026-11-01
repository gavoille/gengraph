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
#define STACK_LEN 256 // taille maximale des piles allouées statiquement, notamment la pile de requêtes

typedef struct query query;

/*
  Notons que dans la pile des séparateurs de groupes, une fermeture a
  toujours l'ouverture correspondante juste avant elle. Cependant, il
  peut y avoir des ouvertures sans fermeture. Voir aussi
  GetCurrentGroupInfo().
*/
enum {
  GROUP_OPENING, // ouverture de groupe
  GROUP_CLOSING, // fermeture de groupe
};

typedef struct {
  int type; // valeur de l'énumération ci-dessus
  int pos; // position dans la pile de la requête avant laquelle se situe le séparateur
  int id; // -1 si aucun ID, seul l'ID de l'ouverture compte
} group_separator;

typedef struct {
  query * stack[STACK_LEN]; // pile des graphes (ou des requêtes de graphes)
  int cur; // numéro de l'élément actuel (= taille de la pile, car à l'indice zéro il y a une sentinelle)

  group_separator groupSeps[STACK_LEN]; // pile des séparateurs de groupes de graphes
  int grpCur; // numéro du dernier séparateur
} query_stack;

extern query_stack QSTACK;


// Réglages indépendants d'une requête spécifique
// (il n'y en a pas beaucoup ici, beaucoup plus dans GenGraph Formats)
typedef struct {
  int seedBits;     // nombre de bits utilisés pour les valeurs aléatoires (-seed-bits)
  bool htmlHelp;    // aide HTML activée avec -html
  bool falseRetVal; // s'il faut renvoyer faux à la fin : c'est le cas si on termine avec -test qui affiche faux

  // paramètres de VIEW dans GenGraph Formats, alloués sur le tas
  char * caption;
  char * scale;
  struct {
    char * filter, * dirtype, * attr, * format;
  } dot;
} settings;

extern settings SETT;


#endif
