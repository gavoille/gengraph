#ifndef GENGRAPH_CLI_H
#define GENGRAPH_CLI_H


#include "common.h"


#define EQUAL(str)   (strcmp(CLI.argv[argNum], str) == 0)
#define CASE_ARG(str) else if (strcmp(CLI.argv[argNum], str) == 0)
#define CASE_ARG_2(str1, str2) else if (strcmp(CLI.argv[argNum], str1) == 0 || strcmp(CLI.argv[argNum], str2) == 0)


#define CMDMAX    1024 // nb maximum de caractères dans une commande

typedef char cmd_string[CMDMAX];


typedef struct {
  int argc; // accès global à argc et argv
  cstring *argv;
} cli_data;


string MakeCMD(string s, int deb, int fin);

cstring GetArgInc(int *argNum);
void NextArg(int *argNum);
void CheckHelp(int *argNum);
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
