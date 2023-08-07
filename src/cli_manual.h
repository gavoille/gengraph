#ifndef GENGRAPH_CLI_MANUAL_H
#define GENGRAPH_CLI_MANUAL_H


#include "manual_parsing.h"

#include <sys/ioctl.h>


parser_buf cli_preprocess_with_wrap(cstring text);

void print_heading(FILE * input_file, int level, string line);

void print_header(FILE * input_file);
void print_manual(FILE * manual, bool single_section);
void print_history(FILE * history);

void print_full_manual(FILE * manual, FILE * history);


extern struct winsize win_size;


#endif
