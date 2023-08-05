#ifndef GENGRAPH_MANUAL_PARSING_H
#define GENGRAPH_MANUAL_PARSING_H


#include "common.h"

#include <ctype.h>


#define BUF_LEN 4096


typedef struct {
  char s[BUF_LEN];
} parser_buf;

typedef parser_buf text_processor(cstring text);

typedef struct {
  cstring src, dest, closing_dest;
  text_processor * callback;
  cstring opening_start_in_src;
  string opening_start_in_dest;
  bool is_open;
} ReplUnit;

typedef struct {
  int nb_units;
  ReplUnit * units;
  cstring escape_str;
  text_processor * plain_text_processor;
} ReplacementData;

#define InitReplacementData(var_name, strs, ...) \
  ReplacementData var_name = { \
    sizeof((ReplUnit[]){ va_args(strs) }) / sizeof(ReplUnit), \
    (ReplUnit[]){ va_args(strs) }, \
    __VA_ARGS__ \
  }

typedef struct {
  cstring src;
  string dest;
} ReplacementState;

typedef struct { int in, out, depth; } OptionCasesStatePos;

typedef struct {
  cstring in_text;
  string out_text;
  bool canonical, spaces2us;
  OptionCasesStatePos next_pos_stack[10];
  int stack_len;
} OptionCasesState;


bool has_prefix(cstring str, cstring prefix);

inline bool none_of(char crt, cstring searched_for)
{ return strchr(searched_for, crt) == NULL && crt != '\0' && crt != '\n'; }

bool _matches_one_of(cstring str, int nb_fields, cstring patterns[], ...);
#define matches_one_of(str, nb_fields, patterns, ...) \
  _matches_one_of(str, nb_fields, (cstring[]){ va_args(patterns), NULL }, __VA_ARGS__, (char[2]){})

int get_heading_level(cstring line);
string get_hint_suffix(string line);

inline bool is_example_start(int indent, cstring line, int * pos)
{
  return indent >= 6 &&
    matches_one_of(line + indent, 0,
      ("Ex:%n", "Ex%*1[ ]:%n", "Ex :%n", "Ex%*[0-9]:%n", "Ex%*[0-9]%*1[ ]:%n", "Ex%*[0-9] :%n"), pos);
}

inline bool is_pre_start(int indent, cstring line, int * pos)
{ return indent >= 6 && matches_one_of(line + indent, 0, ("!!!%n"), pos); }

inline bool is_ul_start(int indent, cstring line)
{ return indent >= 6 && has_prefix(line + indent, "• "); }


ReplUnit * replace(ReplacementState * state, ReplacementData const * data);
parser_buf replace_all(cstring text, ReplacementData const * data);

bool get_option_case(OptionCasesState * state);


void trim_linefeed(string line);

void print_indented(FILE * input_file, int indent, int print_indented, text_processor processor);
void get_indented(FILE * input_file, string buf, int indent);


extern cstring heading_prefixes[];
extern int heading_prefixes_len[], heading_levels_nb;

extern ReplacementData remove_delimiters;


#endif
