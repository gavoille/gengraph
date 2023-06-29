/*
  Ce programme très basique affiche des possibilités de complétion pour Bash.
  Il pourrait être nettement amélioré en faisant une analyse pointue de la
  ligne de commande complète. Pour l'instant, il n'affiche que les noms de
  classes de graphe, les options de premier niveau et les options de deuxième
  niveau.
*/

#include "manual_parsing.h"


int main(int argc, cstring argv[])
{
  /*
    argv[1] : gengraph
    argv[2] : mot à compléter
    argv[3] : mot précédent
    getenv("COMP_LINE") : la ligne de commande complète
    getenv("COMP_POINT") : la position du curseur (qui peut être au milieu de la ligne de commande)
  */

  cstring lastSlash = strrchr(argv[0], '/');
  if (lastSlash == NULL) exit(EXIT_FAILURE);
  parser_buf manualFilename;
  sprintf(manualFilename.s, "%.*s/../MANUAL.txt", (int)(lastSlash - argv[0]), argv[0]);
  FILE * manual = fopen(manualFilename.s, "rb");
  if (manual == NULL) exit(EXIT_FAILURE);

  parser_buf line;
  bool prevGotIt = false;
  cstring curWord = argv[2], prevWord = argv[3];
  int prevLen = strlen(prevWord);
  /* Idéalement, on devrait plutôt utiliser :
        cstring cmd = getenv("COMP_LINE"), cursorPosStr = getenv("COMP_POINT");
        int cursorPos = cursorPosStr == NULL ? strlen(cmd) : atoi(cursorPosStr);
  */

  if (prevLen >= 1 && strchr("<>&", prevWord[prevLen - 1]) != NULL) {
    // Probablement une redirection de descripteur de fichier, et on n'a rien à proposer pour ça
    prevGotIt = true;
  }

  if (!prevGotIt) {
    while (fgets(line.s, BUF_LEN, manual) != NULL) {
      int heading_level = get_heading_level(line.s);
      if (heading_level >= 3) {
        parser_buf option;
        replace_all(line.s + heading_prefixes_len[heading_level], option.s, &remove_delimiters);
        parser_buf word1, word2;
        int nbReadWords = sscanf(option.s, "%s %s", word1.s, word2.s);
        if (nbReadWords >= 2 && streq(word1.s, prevWord)) {
          if (has_prefix(word2.s, "<fichier>")) {
            // Par exemple après « load » ou « -output », on n'a pas une option mais un nom de fichier, donc on n'affiche rien
            prevGotIt = true;
          } else if (has_prefix(word2.s, curWord) &&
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
        parser_buf option;
        replace_all(line.s + heading_prefixes_len[heading_level], option.s, &remove_delimiters);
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
