#include "manual_parsing.h"

#include <ctype.h>


int main(int argc, cstring argv[])
{
  if (getenv("COMP_LINE") == NULL || argc <= 1) {
    fprintf(stderr, "Usage: COMP_LINE='gengraph ...' %s <path-to-manual>\n", argv[0]);
    exit(EXIT_FAILURE);
  }

  FILE * manual = fopen(argv[1], "rb");
  if (manual == NULL) exit(EXIT_FAILURE);

  cstring cmd = getenv("COMP_LINE"), cursorPosStr = getenv("COMP_POINT");
  int cursorPos = cursorPosStr == NULL ? strlen(cmd) : atoi(cursorPosStr);
  int const maxNbLevels = 10;
  char cmdArgsBufs[maxNbLevels][cursorPos + 1];
  int nbReadArgs = 0, posInArg = 0;
  char prevCrt = ' ', delim = ' ';
  bool skipArg = false;
  for (int pos = 0; pos < cursorPos; ++pos) {
    char crt = cmd[pos];
    if (prevCrt == '\\' && delim != '\'' && (delim != '"' || strchr("\\\"$`", crt) != NULL)) {
      cmdArgsBufs[nbReadArgs % maxNbLevels][posInArg - 1] = crt;
    } else if (delim == '\'' || delim == '"') {
      if (crt == delim) {
        delim = ' ';
      } else {
        cmdArgsBufs[nbReadArgs % maxNbLevels][posInArg] = crt;
        ++posInArg;
      }
    } else if (crt == '\'' || crt == '"') {
      delim = crt;
    } else if (crt == '<' || crt == '>') {
      skipArg = true;
      if (cmd[pos + 1] == '&') {
        ++pos;
      }
      while (isspace(cmd[pos + 1])) {
        ++pos;
      }
      if (posInArg > 0) {
        ++nbReadArgs;
        posInArg = 0;
      }
    } else if (isspace(crt)) {
      if (skipArg) {
        posInArg = 0;
      } else if (posInArg > 0 || !isspace(prevCrt)) {
        cmdArgsBufs[nbReadArgs % maxNbLevels][posInArg] = '\0';
        ++nbReadArgs;
        posInArg = 0;
      }
    } else {
      cmdArgsBufs[nbReadArgs % maxNbLevels][posInArg] = crt;
      ++posInArg;
    }
    prevCrt = crt;
  }
  cmdArgsBufs[nbReadArgs % maxNbLevels][posInArg] = '\0';
  cstring cmdArgs[maxNbLevels];
  for (int wordNum = 0; wordNum < maxNbLevels; ++wordNum) {
    cmdArgs[wordNum] = nbReadArgs - wordNum < 1 ? "" : cmdArgsBufs[(nbReadArgs - wordNum) % maxNbLevels];
  }
  if (skipArg) {
    // Probablement une redirection de descripteur de fichier
    printf("- %.*s\n", posInArg, cmdArgsBufs[nbReadArgs % maxNbLevels]);
    goto the_end;
  }

  parser_buf line;
  bool done = false;
  parser_buf foundVar = { "" };
  for (int depth = (nbReadArgs < maxNbLevels ? nbReadArgs : maxNbLevels) - 1; !done && depth >= 0; --depth) {
    rewind(manual);
    while (fgets(line.s, BUF_LEN, manual) != NULL) {
      int heading_level = get_heading_level(line.s);
      if (heading_level >= 3 && line.s[heading_prefixes_len[heading_level]] != '#') {
        parser_buf option_buf = replace_all(line.s + heading_prefixes_len[heading_level], &remove_delimiters), option;
        trim_linefeed(option_buf.s);
        *get_hint_suffix(option_buf.s) = '\0';
        OptionCasesState state = { option_buf.s, option.s };
        while (get_option_case(&state)) {
          parser_buf words[depth + 1];
          int nbRead = 0, pos = 0, subPos;
          while (nbRead <= depth && nbRead < nbReadArgs && sscanf(option.s + pos, "%s%n", words[nbRead].s, &subPos) == 1) {
            string varPos = strchr(words[nbRead].s, '<');
            if (varPos != NULL && nbRead < depth && (nbRead > 0 || varPos > words[nbRead].s)) {
              *varPos = '\0'; // Supprime purement les variables <...> (pas idéal)
            }
            ++nbRead;
            pos += subPos;
          }
          if (nbRead >= depth) {
            int nbEq = 0;
            while (nbEq < depth && (words[nbEq].s[0] == '\0' || streq(words[nbEq].s, cmdArgs[depth - nbEq]))) {
              ++nbEq;
            }
            if (nbEq == depth) {
              if (nbRead > depth) { // On est peut-être un paramètre de cette instruction
                done = true;
                foundVar.s[0] = '\0';
                if (streq(words[depth].s, "<fichier>")) {
                  // Par exemple après « load » ou « -output », on n'a pas une option mais un nom de fichier
                  printf("- %s\n", cmdArgs[0]);
                } else if (words[depth].s[0] == '<') {
                  strcpy(foundVar.s, words[depth].s);
                } else if (words[depth].s[0] != '\0' && has_prefix(words[depth].s, cmdArgs[0])) {
                  // Option ou nom de graphe trouvé
                  printf("%s\n", words[depth].s);
                }
              } else if (!done) { // Les arguments précédents forment une instruction, on est donc à un début d'instruction
                depth = 1;
                goto next_depth;
              }
            }
          }
        }
      }
    }
    next_depth: ;
  }

  if (cmdArgs[0][0] == '\0' && foundVar.s[0] != '\0') {
    printf("%s\n", foundVar.s);
  }
  if (has_prefix("?", cmdArgs[0])) {
    printf("?\n");
  }

the_end:
  fclose(manual);
}
