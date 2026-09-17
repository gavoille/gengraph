#ifndef CLIHE_MANUAL_H
#define CLIHE_MANUAL_H


#include "parsing.h"


void CliheP_printHeader(FILE * inputFile);
void CliheP_printHeading(FILE * inputFile, int level, char * line);
void CliheP_printManual(FILE * manual, bool singleSection);


#endif
