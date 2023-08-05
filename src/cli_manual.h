#ifndef GENGRAPH_CLI_MANUAL_H
#define GENGRAPH_CLI_MANUAL_H


#include "manual_parsing.h"


parser_buf cli_preprocessor(cstring text);

void _print_between_patterns(cstring str, int nb_patterns, cstring seps_and_pats[][2], cstring end_str);
#define print_between_patterns(str, seps_and_pats, end_str) \
  _print_between_patterns(str, \
    ARRAY_SIZE((cstring[]){ va_args(seps_and_pats) }) / 2, \
    (cstring (* )[2])(cstring[]){ va_args(seps_and_pats) }, end_str)

void print_heading(FILE * input_file, int level, parser_buf line);

void print_manual(FILE * manual, int min_indent);
void print_history(FILE * history);

void _print_manual_section(FILE * manual, long section_pos, bool only_heading);
#define print_manual_section(manual, section_pos, ...) \
  _print_manual_section(manual, section_pos, (bool[1]){ __VA_ARGS__ }[0])
void print_full_manual(FILE * manual, FILE * history);


extern struct winsize win_size;


#endif
