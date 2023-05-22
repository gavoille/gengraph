#ifndef GENGRAPH_MANUAL_PARSING_H
#define GENGRAPH_MANUAL_PARSING_H


#include "common.h"


#define BUF_LEN 1024


typedef char parser_buf[BUF_LEN];
typedef string (* text_processor)(string text);

typedef struct {
  cstring src, dest, closing_dest;
  text_processor callback;
  bool no_escape;
  cstring opening_start_in_src;
  string opening_start_in_dest;
} ReplUnit;

typedef struct {
  int nb_units;
  ReplUnit * units;
  cstring escape_str;
} ReplacementData;

#define InitReplacementData(var_name, strs, ...) \
  ReplacementData var_name = { \
    sizeof((ReplUnit[]){ va_args(strs) }) / sizeof(ReplUnit), \
    (ReplUnit[]){ va_args(strs) }, \
    __VA_ARGS__ \
  }


inline bool none_of(char crt, cstring searched_for)
{ return strchr(searched_for, crt) == NULL && crt != '\0' && crt != '\n'; }

inline bool has_prefix(cstring str, cstring prefix)
{ return strncmp(str, prefix, strlen(prefix)) == 0; }

bool _matches_one_of(cstring str, int nb_fields, cstring patterns[], ...);
#define matches_one_of(str, nb_fields, patterns, ...) \
  _matches_one_of(str, nb_fields, (cstring[]){ va_args(patterns), NULL }, __VA_ARGS__, (char[2]){})


int get_heading_level(cstring line);

inline bool is_example_start(int indent, cstring line, int * pos)
{ return indent >= 8 && matches_one_of(line + indent, 0, ("Ex :%n", "Ex :%n", "Ex%*[0-9] :%n", "Ex%*[0-9] :%n"), pos); }

inline bool is_pre_start(int indent, cstring line, int * pos)
{ return indent >= 8 && matches_one_of(line + indent, 0, ("!!!%n"), pos); }

inline bool is_ul_start(int indent, cstring line)
{ return indent >= 8 && has_prefix(line + indent, "• "); }


int replace(cstring * src_ptr, string * dest_ptr, ReplacementData const * data);
string replace_all(cstring src, string dest, ReplacementData const * data);

string same_text(string text);
string gen_id(string text);


void trim_linefeed(string line);

void _print_indented(FILE * input_file, int indent, char * line, text_processor processor);
#define print_indented(input_file, indent, line, ...) \
  _print_indented(input_file, indent, line, (text_processor[1]){ __VA_ARGS__ }[0])


extern cstring heading_prefixes[];
extern int heading_prefixes_len[], heading_levels_nb;

extern ReplacementData remove_delimiters;


#endif
