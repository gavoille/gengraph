#ifndef GENGRAPH_MANUAL_PARSING_H
#define GENGRAPH_MANUAL_PARSING_H


#include "common.h"


#define BUF_LEN 4096


typedef struct {
  char const * src, * dest, * closing_dest;
  char const * (* callback)(char const * text);
  char const * closing_src;
  bool no_escape;
  char const * opening_start_in_src;
  char * opening_start_in_dest;
} ReplUnit;

typedef struct {
  int nb_units;
  ReplUnit * units;
  char const * escape_str;
} ReplacementData;

#define InitReplacementData(var_name, strs, ...) \
  ReplacementData var_name = { \
    sizeof((ReplUnit[]){ va_args(strs) }) / sizeof(ReplUnit), \
    (ReplUnit[]){ va_args(strs) }, \
    __VA_ARGS__ \
  }


char const * same_text(char const * text);
char const * gen_id(char const * text);


#endif
