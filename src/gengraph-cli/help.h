#ifndef GENGRAPH_CLI_HELP_H
#define GENGRAPH_CLI_HELP_H


#include "common.h"


#define FatalErrorSeeHelp(...) \
  do { Error(__VA_ARGS__); HelpOnSection(); assert(false); exit(EXIT_FAILURE); } while (false)


typedef struct {
  cstring format;
  void * ptr;
} ScanfElem; // pour NextArg() : permet de rendre facultatifs les paramètres de la fonction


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
