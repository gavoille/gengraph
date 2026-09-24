#ifndef GENGRAPH_SYNTAX_SELECTORS_H
#define GENGRAPH_SYNTAX_SELECTORS_H


#include "../common.h"


// Type opaque pour le filtrage d'entiers (principalement pour load et -test prop)
typedef struct intsel intsel_t;


intsel_t * new_intsel(char const * desc);
intsel_t * clone_intsel(intsel_t * sel);
void free_intsel(intsel_t * sel);

bool IntSelMatch(intsel_t const * sel, int nb);
fixed_str IntSelDesc(intsel_t const * sel);


#endif
