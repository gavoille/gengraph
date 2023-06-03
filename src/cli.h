#ifndef GENGRAPH_CLI_H
#define GENGRAPH_CLI_H


#include "common.h"

#include <unistd.h>


#define CMDMAX    1024 // nb maximum de caractères acceptés dans une commande

typedef struct {
  char s[CMDMAX];
} cmd_string;

typedef struct {
  cstring format;
  void * ptr;
} ScanfElem;


#define CASE_ARG(str) \
  else if (streq(CLI.curArg, str))
#define CASE_ARG_2(str1, str2) \
  else if (streq(CLI.curArg, str1) || streq(CLI.curArg, str2))

typedef struct {
  int argc; // accès global à argc et argv
  cstring * argv;

  int argsStackLen, argsStack[5]; // indices des paramètres désignant la section de l'aide en cours de traitement
  int curArgNum; // paramètre en cours de traitement
  cstring curArg;
} cli_data;


cmd_string MakeCMD(int beg, int end);

void PipeDot(void);
void Visu(void);
void Visuh(void);
void MainCC(void);

string TopChrono(int i);

string millier(long i);


// cli_help.c
void CheckHelp(int level);
cstring _NextArg(cstring desc, ScanfElem toScan);
#define NextArg(desc, ...) _NextArg(desc, (ScanfElem){ __VA_ARGS__ })

void Help(void);
void HelpAPropos(void);
void ListGraphs(void);
void Version(void);


extern cli_data CLI;


#endif
