#ifndef GENGRAPH_CLI_CONFIG_H
#define GENGRAPH_CLI_CONFIG_H


#include <stdbool.h>


typedef struct {
  char const * toRoot, * bin, * data, * doc;
  bool relative;
} AppPaths;

extern AppPaths APP_PATHS;


#endif
