#ifndef CLIH_H
#define CLIH_H


#include <stdio.h>
#include <stdbool.h>


#ifdef __cplusplus
   extern "C" {
#endif


#define CLIH_BUF_LEN 4096

typedef struct {
   char s[CLIH_BUF_LEN];
} Clih_ParserBuf;


typedef struct {
   int rows, cols;
} Clih_WinSize;


enum { // Commands accepted by Clih_printHeadings()
   CLIH_INSTR_MAIN = 1, // Beginning with ''
   CLIH_INSTR_CODE = 2, // Beginning with ``
};

enum { // Codes for special texts stored in Clih_specialTexts
   CLIH_TEXT_LANG,
   CLIH_TEXT_META_AUTHOR,
   CLIH_TEXT_META_DESCRIPTION,
   CLIH_TEXT_META_KEYWORDS,
   CLIH_TEXT_TOC_TITLE,
   CLIH_TEXT_PREVIOUS_LINK_TOOLTIP,
   CLIH_TEXT_NEXT_LINK_TOOLTIP,
   CLIH_TEXT_FILTER_FIELD,
   CLIH_TEXT_END,
};


void Clih_updateWinSize(int fd);

Clih_ParserBuf Clih_format(char const * text);
Clih_ParserBuf Clih_formatAndWrap(char const * text);

void Clih_printManual(FILE * manual, FILE * changelog);

bool Clih_printSection(FILE * manual, char const * instr);
bool Clih_printSectionsAPropos(FILE * manual, char const * text);
bool Clih_printHeadings(FILE * manual, int accepted);

void Clih_printHtmlManual(FILE * templat, FILE * manual, FILE * changelog);

void Clih_printCompletion(FILE * manual, char const * cmd);

void Clih_instrCasesPrintAll(FILE * file, bool ids);


extern Clih_WinSize Clih_winSize;
extern char const * Clih_htmlIndentation;
extern int Clih_changelogVersionsHeadingLevel;
extern char const * Clih_specialTexts[CLIH_TEXT_END];
extern bool Clih_singleLetterVariables;
extern bool Clih_showSyntaxErrors;


#ifdef __cplusplus
   }
#endif


#endif
