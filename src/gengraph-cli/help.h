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
  cstring format;
  void * ptr;
} ScanfElem; // pour NextArg() : permet de rendre facultatifs les paramètres de la fonction


void CheckHelp(int level);
void CheckHelpTestProp(int level, bool isProp);
cstring _NextArg(cstring desc, ScanfElem toScan);
#define NextArg(desc, ...) _NextArg(desc, (ScanfElem){ __VA_ARGS__ })
bool HasThisNextArg(cstring str);
void HelpOnSection(char const * instr);
fixed_str GetCurInstrStr(void);

void Help(void);
void HelpAPropos(void);
void ListCommands(int mode);
void Version(void);


#endif
