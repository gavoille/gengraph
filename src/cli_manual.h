#ifndef GENGRAPH_CLI_MANUAL_H
#define GENGRAPH_CLI_MANUAL_H


#include "manual_parsing.h"

#include <sys/ioctl.h>


parser_buf cli_preprocess_with_wrap(cstring text);

void print_heading(FILE * input_file, int level, string line);

void print_header(FILE * input_file);
void print_manual(FILE * manual, int min_indent);
void print_history(FILE * history);

void _print_manual_section(FILE * manual, long section_pos, bool only_heading);
#define print_manual_section(manual, section_pos, ...) \
  _print_manual_section(manual, section_pos, (bool[1]){ __VA_ARGS__ }[0])
void print_full_manual(FILE * manual, FILE * history);


extern struct winsize win_size;


#endif
