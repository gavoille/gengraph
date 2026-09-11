#ifndef GENGRAPH_GUI_COMMAND_PARAM_H
#define GENGRAPH_GUI_COMMAND_PARAM_H


#include <gengraph-cli/command/command.h>

#include <cwx/cwx.h>

#include <setjmp.h>


typedef struct {
  int value;
  cwxPanel panel;
} IntListOneValue;

DeclareList(IntListOneValue);

typedef struct {
  cwxPanel firstPanel;
  int_list_info info;
  List(IntListOneValue) list;
  int firstIndex; // dans commData.param.i
} IntListValue;

typedef union {
  int intValue;
  double floatValue;
  char stringValue[256];
  IntListValue intListValue;
} ParamValue;

DeclareSlice(ParamValue);

extern Slice(ParamValue) paramValues;
extern ParamValue * paramValuePtr;
extern int groupItem;

extern command_data commData;

extern int (* applyParamGUIPreCreation[CPARAM_COUNT])(command_param param);
extern apply_param_t applyParamGUICreation[CPARAM_COUNT], applyParamGUI[CPARAM_COUNT];


// main.c

extern cwxFrame * frame;
extern cwxPanel paramPanel;

extern jmp_buf abortGenJmp;


#endif
