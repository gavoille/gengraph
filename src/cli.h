#ifndef GENGRAPH_CLI_H
#define GENGRAPH_CLI_H


#include "common.h"


#define CMDMAX    1024 // nb maximum de caractères dans une commande
#define PARAMSIZE 1024 // taille mémoire des buffers FPARAM et CPARAM (en octets)

typedef char cmd_string[CMDMAX];


typedef struct {
  int argc; // accès global à argc et argv
  cstring *argv;
} cli_data;


string MakeCMD(string s, int deb, int fin);

cstring GetArgInc(int *i);
void NextArg(int *i);
void CheckHelp(int *i);
void Help(int i);
void ListGraphs(void);
void Version(void);
void PipeDot(int j);
void Visu(int j);
void Visuh(int j);
void MainCC(int j);

string TopChrono(int i);

void ruling(cstring s, int n);

string millier(long i);


extern cli_data CLI;


#endif
