#ifndef GENGRAPH_CLI_H
#define GENGRAPH_CLI_H


#include "common.h"

#include <unistd.h>


#define Q_STACK_LEN 256 // taille maximale de la pile de requêtes (allouée statiquement)

#define CMDMAX    1024 // nb maximum de caractères acceptés dans une commande

typedef struct {
  char s[CMDMAX];
} cmd_string;

typedef struct {
  cstring format;
  void * ptr;
} ScanfElem; // pour NextArg() : permet de rendre les paramètres facultatifs


typedef struct {
  int argc; // accès global à argc et argv
  cstring * argv;

  int argsStackLen, argsStack[5]; // indices des paramètres désignant la section de l'aide en cours de traitement
  int curArgNum; // paramètre en cours de traitement
  cstring curArg;
} cli_data;


cmd_string GetInvocationCmd(void);

cstring TopChrono(int i);

inline void ruling(cstring s, int n)
{
  for (int i = 0; i < n; ++i) {
    printf("%s", s);
  }
}

inline void bar(void) // barre de séparation
{ ruling("―", 80); printf("\n"); }

cstring millier(long i);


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
