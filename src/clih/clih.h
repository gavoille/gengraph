#ifndef CLIH_H
#define CLIH_H


#include <stdio.h>
#include <stdbool.h>


#define CLIH_BUF_LEN 4096

typedef struct {
  char s[CLIH_BUF_LEN];
} Clih_ParserBuf;


typedef struct {
  int rows, cols;
} Clih_WinSize;


enum { // Commandes acceptées par Clih_printHeadings()
  CLIH_INSTR_MAIN = 1, // Commençant par ''
  CLIH_INSTR_CODE = 2, // Commençant par ``
};

enum { // Codes de textes spéciaux stockées dans Clih_specialTexts
  CLIH_TEXT_META_AUTHOR,
  CLIH_TEXT_META_DESCRIPTION,
  CLIH_TEXT_META_KEYWORDS,
  CLIH_TEXT_TOC_TITLE,
  CLIH_TEXT_PREVIOUS_LINK_TOOLTIP,
  CLIH_TEXT_NEXT_LINK_TOOLTIP,
  CLIH_TEXT_END,
};


void Clih_updateWinSize(int fd);

Clih_ParserBuf Clih_format(char const * text);
Clih_ParserBuf Clih_formatAndWrap(char const * text);

void Clih_printManual(FILE * manual, FILE * history);

bool Clih_printSection(FILE * manual, char const * instr);
bool Clih_printSectionsAPropos(FILE * manual, char const * text);
bool Clih_printHeadings(FILE * manual, int accepted);

void Clih_printHtmlManual(FILE * template, FILE * manual, FILE * history);

void Clih_printCompletion(FILE * manual, char const * cmd);


extern Clih_WinSize Clih_winSize;
extern char const * Clih_specialTexts[CLIH_TEXT_END];


#endif
