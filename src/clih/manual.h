#ifndef CLIH_MANUAL_H
#define CLIH_MANUAL_H


#include "parsing.h"


void printHeader(FILE * inputFile);
void printHeading(FILE * inputFile, int level, char * line);
void printManual(FILE * manual, bool singleSection);
void printHistory(FILE * history);


#endif
