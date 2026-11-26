#ifndef CLIHE_MANUAL_H
#define CLIHE_MANUAL_H


#include "parsing.h"


void CliheP_printHeader(HM_OStream * output, HM_IStream * input);
void CliheP_printHeading(HM_OStream * output, HM_IStream * input, int level, char * line);
void CliheP_printManual(HM_OStream * output, HM_IStream * input, bool singleSection);


#endif
