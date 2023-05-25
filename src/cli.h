#ifndef GENGRAPH_CLI_H
#define GENGRAPH_CLI_H


#include "common.h"


#define EQUAL(s)   (strcmp(CLI.argv[i],s)==0)
#define PREFIX(s)  (strncmp(CLI.argv[i],s,strlen(s))==0)
#define SUFFIX(s)  (strncmp(CLI.argv[i]+max((int)(strlen(CLI.argv[i])-strlen(s)),0),s,strlen(s))==0)


#define CMDMAX    1024 // nb maximum de caractères dans une commande

typedef char cmd_string[CMDMAX];


typedef struct {
  int argc; // accès global à argc et argv
  cstring *argv;
} cli_data;


string MakeCMD(string s, int deb, int fin);

cstring GetArgInc(int *i);
void NextArg(int *i);
void CheckHelp(int *i);
void Help(int argNum);
void ListGraphs(void);
void Version(void);
void PipeDot(int j);
void Visu(int j);
void Visuh(int j);
void MainCC(int j);

string TopChrono(int i);

string millier(long i);


extern cli_data CLI;


#endif
