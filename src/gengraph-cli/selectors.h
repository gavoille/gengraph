#ifndef GENGRAPH_SELECTORS_H
#define GENGRAPH_SELECTORS_H


#include <gengraph-lib/common.h>


// Type opaque pour le filtrage d'entiers (principalement pour -test prop)
typedef struct intsel intsel_t;


intsel_t * new_intsel(cstring desc);
void free_intsel(intsel_t * sel);

bool IntSelMatch(intsel_t const * sel, int nb);
void IntSelWriteDesc(intsel_t const * sel, string buf);


#endif
