#ifndef GENGRAPH_FORMATS_SELECTORS_H
#define GENGRAPH_FORMATS_SELECTORS_H


#include <gengraph/common.h>


// Type opaque pour le filtrage d'entiers (principalement pour load et -test prop)
typedef struct intsel intsel_t;

// Chaine à longueur maximale fixe pour le retour de IntSelDesc (semblable à cmd_string de GenGraph CLI)
typedef struct {
  char s[1024];
} fixed_str;


intsel_t * new_intsel(cstring desc);
void free_intsel(intsel_t * sel);

bool IntSelMatch(intsel_t const * sel, int nb);
fixed_str IntSelDesc(intsel_t const * sel);


#endif
