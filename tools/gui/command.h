#ifndef GENGRAPH_GUI_COMMAND_H
#define GENGRAPH_GUI_COMMAND_H


#include <gengraph-cli/command/command.h>

#include <cwx/cwx.h>

#include <setjmp.h>


typedef union {
  int intValue;
  double floatValue;
  char stringValue[256];
} ParamValue;

DeclareSlice(ParamValue);

extern Slice(ParamValue) paramValues;
extern ParamValue * paramValuePtr;
extern int groupItem;

extern int (* applyParamGuiPreCreation[CPARAM_COUNT])(command_param param);
extern apply_param_t applyParamGuiCreation[CPARAM_COUNT], applyParamGui[CPARAM_COUNT];


// main.c

extern cwxFrame * frame;
extern cwxPanel paramPanel;

extern jmp_buf abortGenJmp;


#endif
