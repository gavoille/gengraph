#ifndef GENGRAPH_CLI_H
#define GENGRAPH_CLI_H


#include "common.h"


#define CASE_ARG(str) \
  else if (streq(CLI.argv[argNum], str))
#define CASE_ARG_2(str1, str2) \
  else if (streq(CLI.argv[argNum], str1) || streq(CLI.argv[argNum], str2))


#define CMDMAX    1024 // nb maximum de caractères dans une commande

typedef char cmd_string[CMDMAX];


typedef struct {
  int argc; // accès global à argc et argv
  cstring *argv;
} cli_data;


string MakeCMD(string s, int deb, int fin);

cstring NextArg(int *argNum);
void CheckHelp(int argNum);

void Help(int argNum);
void ListGraphs(void);
void Version(void);
void PipeDot(int j);

void Visu(int j);
void Visuh(int j);
void MainCC(int j);

string TopChrono(int argNum);

string millier(long argNum);


extern cli_data CLI;


#endif
