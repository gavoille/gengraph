#ifndef GENGRAPH_GUI_COMMAND_PARAM_H
#define GENGRAPH_GUI_COMMAND_PARAM_H


#include <gengraph-cli/command/command.h>

#include <cwx/cwx.h>

#include <setjmp.h>


typedef union ParamValue ParamValue;
typedef struct List(ParamValue_) * List(ParamValue);

typedef struct {
  cwxPanel panel;
  List(ParamValue) list;
  int wantedLen;
} ListValue;

union ParamValue {
  int intValue;
  double floatValue;
  char stringValue[256];
  ListValue listValue;
};

DeclareList(ParamValue);

extern List(ParamValue) paramValues, * paramValueIt, paramValuesRev;
extern int groupItem;

extern command_data commData;

extern cwxPanel * curPanel;

extern int (* applyParamGUIPreCreation[CPARAM_COUNT])(command_param param);
extern apply_param_t applyParamGUICreation[CPARAM_COUNT], applyParamGUI[CPARAM_COUNT];


// main.c

extern cwxFrame * frame;
extern cwxPanel paramPanel;

extern jmp_buf abortGenJmp;


#endif
