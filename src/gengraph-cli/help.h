#ifndef GENGRAPH_CLI_HELP_H
#define GENGRAPH_CLI_HELP_H


#include "common.h"


// Comme FatalError, mais affiche en plus l'aide sur la commande en cours
#define FatalErrorSeeHelp(...) \
  do { \
    Error(__VA_ARGS__); \
    HelpOnSection(GetCurInstrStr().s); \
    assert(false); \
    exit(EXIT_FAILURE); \
  } while (false)


typedef struct {
  char const * format;
  void * ptr;
} ScanfElem; // pour NextArg() : permet de rendre facultatifs les paramètres de la fonction


fixed_str GetFilePath(char const * filename, char const * folder);
fixed_str PathToUrl(char const * path);

bool CheckHelp(int level);
bool CheckHelpTestProp(int level, bool isProp);
char const * _NextArg(char const * desc, ScanfElem toScan);
#define NextArg(desc, ...) _NextArg(desc, (ScanfElem){ __VA_ARGS__ })
bool HasThisNextArg(char const * str);
void HelpOnSection(char const * instr);
fixed_str GetCurInstrStr(void);

void Help(void);
void HelpAPropos(void);
void ListCommands(int mode);
void Version(void);


#endif
