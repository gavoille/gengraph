#ifndef CLIHE_H
#define CLIHE_H


#include <stdio.h>
#include <stdbool.h>


#ifdef __cplusplus
   extern "C" {
#endif


#define CLIHE_BUF_LEN 4096

typedef struct {
   char s[CLIHE_BUF_LEN];
} Clihe_ParserBuf;


typedef struct {
   int rows, cols;
} Clihe_WinSize;


enum { // Commands accepted by Clihe_printHeadings()
   CLIHE_INSTR_MAIN = 1, // Beginning with ''
   CLIHE_INSTR_CODE = 2, // Beginning with ``
};

enum { // Codes for special texts stored in Clihe_specialTexts
   CLIHE_TEXT_LANG,
   CLIHE_TEXT_META_AUTHOR,
   CLIHE_TEXT_META_DESCRIPTION,
   CLIHE_TEXT_META_KEYWORDS,
   CLIHE_TEXT_TOC_TITLE,
   CLIHE_TEXT_PREVIOUS_LINK_TOOLTIP,
   CLIHE_TEXT_NEXT_LINK_TOOLTIP,
   CLIHE_TEXT_FILTER_FIELD,
   CLIHE_TEXT_END,
};


void Clihe_updateWinSize(int fd);

Clihe_ParserBuf Clihe_format(char const * text);
Clihe_ParserBuf Clihe_formatAndWrap(char const * text);

void Clihe_printManual(FILE * manual, FILE * changelog);

bool Clihe_printSection(FILE * manual, char const * instr);
bool Clihe_printSectionsAPropos(FILE * manual, char const * text);
bool Clihe_printHeadings(FILE * manual, int accepted);

void Clihe_printHtmlManual(FILE * templat, FILE * manual, FILE * changelog);

void Clihe_printCompletion(FILE * manual, char const * cmd);
char * Clihe_completionGenerator(FILE * manual, char const * cmd); // Give NULL arguments after the first call for a completion

void Clihe_instrCasesPrintAll(FILE * file, bool ids);


extern Clihe_WinSize Clihe_winSize;
extern char const * Clihe_htmlIndentation;
extern int Clihe_changelogVersionsHeadingLevel;
extern char const * Clihe_specialTexts[CLIHE_TEXT_END];
extern bool Clihe_singleLetterVariables;
extern bool Clihe_showSyntaxErrors;


#ifdef __cplusplus
   }
#endif


#endif
