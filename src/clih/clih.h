#ifndef CLIH_H
#define CLIH_H


#include "parsing.h"

#include <sys/ioctl.h>


parser_buf cli_preprocess_with_wrap(cstring text);

void Clih_printHeader(FILE * input_file);
void Clih_printHeading(FILE * input_file, int level, string line);
void Clih_printManualSection(FILE * manual);
void Clih_printHistory(FILE * history);

void Clih_printManual(FILE * manual, FILE * history);

void Clih_printHtmlManual(FILE * template, FILE * manual, FILE * history);

void Clih_printCompletion(FILE * manual, cstring cmd);


extern struct winsize win_size;


#endif
