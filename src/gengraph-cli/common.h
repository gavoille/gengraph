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
  int cur; // numéro de l'élément actuel
} query_stack;

extern query_stack QSTACK;


#endif
