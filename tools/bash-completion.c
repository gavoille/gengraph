/*
  Ce programme très basique affiche des possibilités de complétion pour Bash.
  Il pourrait être nettement amélioré en faisant une analyse pointue de la
  ligne de commande complète. Pour l'instant, il n'affiche que les noms de
  classes de graphe, les options de premier niveau et les options de deuxième
  niveau.

  Il cherche le fichier MANUAL.txt dans son dossier parent, et n'est donc pas
  prévu pour être installé.
*/

#include "manual_parsing.h"


int main(int argc, cstring argv[])
{
  if (getenv("COMP_LINE") == NULL) exit(EXIT_FAILURE);

  cstring lastSlash = strrchr(argv[0], '/');
  if (lastSlash == NULL) exit(EXIT_FAILURE);
  parser_buf manualFilename;
  sprintf(manualFilename.s, "%.*s/../MANUAL.txt", (int)(lastSlash - argv[0]), argv[0]);
  FILE * manual = fopen(manualFilename.s, "rb");
  if (manual == NULL) exit(EXIT_FAILURE);

  cstring cmd = getenv("COMP_LINE"), cursorPosStr = getenv("COMP_POINT");
  int cursorPos = cursorPosStr == NULL ? strlen(cmd) : atoi(cursorPosStr);
  char allBeforePos[cursorPos + 1], curWord[cursorPos + 1], prevWord[cursorPos + 1];
  sprintf(allBeforePos, "%.*s", cursorPos, cmd);
  int pos = 0, prevPos = -1, subPos = -1;
  while (sscanf(allBeforePos + pos, "%s%n", curWord, &subPos) == 1 && pos + subPos < cursorPos) {
    strcpy(prevWord, curWord);
    prevPos = pos;
    pos += subPos;
    subPos = -1;
  }
  if (subPos < 0) {
    curWord[0] = '\0';
  }
  if (prevPos <= 0) {
    prevWord[0] = '\0';
  }
  int prevLen = strlen(prevWord);
  /*
    En fait, curWord et prevWord sont fournis dans argv[2] et argv[3],
    mais idéalement ce programme devrait analyser toute la ligne de commande jusqu'au curseur.
    Le programme a aussi le défaut de ne pas reconnaitre l'échappement avec ", ' ou \.
  */

  parser_buf line;
  bool prevGotIt = false;

  if (prevLen >= 1 && strchr("<>&", prevWord[prevLen - 1]) != NULL) {
    // Probablement une redirection de descripteur de fichier, et on n'a rien à proposer pour ça
    prevGotIt = true;
  }

  if (!prevGotIt) {
    while (fgets(line.s, BUF_LEN, manual) != NULL) {
      int heading_level = get_heading_level(line.s);
      if (heading_level >= 3) {
        parser_buf option = replace_all(line.s + heading_prefixes_len[heading_level], &remove_delimiters);
        parser_buf word1, word2;
        int nbReadWords = sscanf(option.s, "%s %s", word1.s, word2.s);
        if (nbReadWords >= 2 && streq(word1.s, prevWord)) {
          if (has_prefix(word2.s, "<fichier>")) {
            // Par exemple après « load » ou « -output », on n'a pas une option mais un nom de fichier, donc on n'affiche rien
            prevGotIt = true;
          } else if (word1.s[0] == '-' && has_prefix(word2.s, curWord) &&
              strchr(word2.s, '[') == NULL && strchr(word2.s, '<') == NULL && strchr(word2.s, '|') == NULL) {
            // Il semble qu'on a affaire à une option de deuxième niveau
            printf("%s\n", word2.s);
            prevGotIt = true;
          }
        }
      }
    }
  }

  if (!prevGotIt) {
    rewind(manual);
    // Affiche les options et noms de graphes
    while (fgets(line.s, BUF_LEN, manual) != NULL) {
      int heading_level = get_heading_level(line.s);
      if (heading_level >= 3) {
        parser_buf option = replace_all(line.s + heading_prefixes_len[heading_level], &remove_delimiters);
        if (has_prefix(option.s, curWord)) {
          parser_buf word1;
          sscanf(option.s, "%s", word1.s);
          printf("%s\n", word1.s);
        }
      }
    }
  }

  fclose(manual);
}
