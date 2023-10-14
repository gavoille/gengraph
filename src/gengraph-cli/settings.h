#ifndef GENGRAPH_CLI_SETTINGS_H
#define GENGRAPH_CLI_SETTINGS_H


#include "query_test.h"
#include <gengraph/graph.h>


// Réglages indépendants d'une requête spécifique
typedef struct {
  // propriétés et tests mis en place
  qprop_t prop;     // propriété définie par -prop
  qtest_t tests[8]; // pile de tests définis par -test
  int curTest;      // indice du dernier test défini

  // autre
  unsigned seed; // dernière graine du générateur d'aléatoire (soit la première, soit définie avec -seed)
  bool htmlHelp; // aide HTML activée avec -html
} settings;

extern settings SETT;


#endif
