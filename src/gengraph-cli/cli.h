#ifndef GENGRAPH_CLI_H
#define GENGRAPH_CLI_H


#include <gengraph/common.h>

#include <unistd.h>


#define Q_STACK_LEN 256 // taille maximale de la pile de requêtes (allouée statiquement)


#define FatalErrorSeeHelp(...) \
  do { Error(__VA_ARGS__); HelpOnSection(); assert(false); exit(EXIT_FAILURE); } while (false)


#define CMDMAX 1024 // taille du tampon pour les outils interactifs

typedef struct {
  char s[CMDMAX];
} cmd_string;


typedef struct {
  cstring format;
  void * ptr;
} ScanfElem; // pour NextArg() : permet de rendre facultatifs les paramètres de la fonction


cmd_string GetInvocationCmd(void);

cstring TopChrono(int i);

inline void Ruling(cstring s, int n)
{
  for (int i = 0; i < n; ++i) {
    printf("%s", s);
  }
}

inline void Bar(void) // barre de séparation
{ Ruling("―", 80); printf("\n"); }

cstring FormatInt(long i);


// cli_help.c
void CheckHelp(int level);
cstring _NextArg(cstring desc, ScanfElem toScan);
#define NextArg(desc, ...) _NextArg(desc, (ScanfElem){ __VA_ARGS__ })
void HelpOnSection(void);
cmd_string GetCurInstrStr(void);

void Help(void);
void HelpAPropos(void);
void ListInstructions(int mode);
void Version(void);


#endif
