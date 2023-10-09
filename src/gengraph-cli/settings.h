#ifndef GENGRAPH_CLI_SETTINGS_H
#define GENGRAPH_CLI_SETTINGS_H


#include "query_test.h"
#include <gengraph/graph.h>


// Réglages indépendants d'une requête spécifique
typedef struct {
  // format de la sortie
  int format;    // type de la sortie défini par -format
  int vertex0;   // voisinage du sommet à afficher pour -format vertex
  int label;     // -label : affichage des labels des sommets
  bool header;   // -header
  int width;     // -width : nb maximum d'arêtes ou de sommets isolés affichés par ligne
  int shift;     // début de la numérotation des sommets (utilisé en interne par -output-sum)
  int vSize;     // code pour la taille des sommets (actuellement, soit 0 soit 1)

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
