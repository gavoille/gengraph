#ifndef CLIH_MANUAL_H
#define CLIH_MANUAL_H


#include "parsing.h"


void ClihP_printHeader(FILE * inputFile);
void ClihP_printHeading(FILE * inputFile, int level, char * line);
void ClihP_printManual(FILE * manual, bool singleSection);


#endif
