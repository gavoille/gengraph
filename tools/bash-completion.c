#include "manual_parsing.h"


int main(int argc, cstring argv[])
{
  if (getenv("COMP_LINE") == NULL) exit(EXIT_FAILURE);

  FILE * manual = fopen(argv[1], "rb");
  if (manual == NULL) exit(EXIT_FAILURE);

  cstring cmd = getenv("COMP_LINE"), cursorPosStr = getenv("COMP_POINT");
  int cursorPos = cursorPosStr == NULL ? strlen(cmd) : atoi(cursorPosStr);
  int const maxNbLevels = 10;
  char cmdWordsBufs[maxNbLevels][cursorPos + 1];
  int nbRead = 0, posInWord = 0;
  char prevCrt = ' ', delim = ' ';
  for (int pos = 0; pos < cursorPos; ++pos) {
    char crt = cmd[pos];
    if (prevCrt == '\\' && delim != '\'') {
      cmdWordsBufs[nbRead % maxNbLevels][posInWord - 1] = crt;
    } else if (delim == '\'' || delim == '"') {
      if (crt == delim) {
        delim = ' ';
      } else {
        cmdWordsBufs[nbRead % maxNbLevels][posInWord] = crt;
        ++posInWord;
      }
    } else if (crt == ' ') {
      if (posInWord > 0 || prevCrt != ' ') {
        cmdWordsBufs[nbRead % maxNbLevels][posInWord] = '\0';
        ++nbRead;
        posInWord = 0;
      }
    } else {
      cmdWordsBufs[nbRead % maxNbLevels][posInWord] = crt;
      ++posInWord;
    }
    prevCrt = crt;
  }
  cmdWordsBufs[nbRead % maxNbLevels][posInWord] = '\0';
  ++nbRead;
  cstring cmdWords[maxNbLevels];
  for (int wordNum = 0; wordNum < maxNbLevels; ++wordNum) {
    --nbRead;
    cmdWords[wordNum] = nbRead < 1 ? "" : cmdWordsBufs[nbRead % maxNbLevels];
  }

  parser_buf line;
  bool done = false;

  int prevLen = strlen(cmdWords[1]);
  if ((prevLen >= 1 && strchr("<>&", cmdWords[1][prevLen - 1]) != NULL) || cmdWords[0][0] == '<') {
    // Probablement une redirection de descripteur de fichier, et on n'a rien à proposer pour ça
    done = true;
  }

  for (int depth = maxNbLevels - 1; !done && depth >= 0; --depth) {
    rewind(manual);
    while (fgets(line.s, BUF_LEN, manual) != NULL) {
      int heading_level = get_heading_level(line.s);
      if (heading_level >= 3) {
        parser_buf option_buf = replace_all(line.s + heading_prefixes_len[heading_level], &remove_delimiters), option;
        trim_linefeed(option_buf.s);
        *get_hint_suffix(option_buf.s) = '\0';
        OptionCasesState state = { option_buf.s, option.s };
        while (get_option_case(&state)) {
          parser_buf words[depth + 1];
          int nbRead = 0, pos = 0, subPos;
          while (nbRead <= depth && sscanf(option.s + pos, "%s%n", words[nbRead].s, &subPos) == 1) {
            ++nbRead;
            pos += subPos;
          }
          if (nbRead > depth) {
            int nbEq = 0;
            while (nbEq < depth && (streq(words[nbEq].s, cmdWords[depth - nbEq]) ||
                (nbEq > 0 && words[nbEq].s[0] == '<' && words[nbEq].s[strlen(words[nbEq].s) - 1] == '>'))) {
              ++nbEq;
            }
            if (nbEq == depth) {
              done = true;
              if (streq(words[depth].s, "<fichier>")) {
                // Par exemple après « load » ou « -output », on n'a pas une option mais un nom de fichier
                printf("- %s\n", cmdWords[0]);
              } else if (has_prefix(words[depth].s, cmdWords[0]) && strchr(words[depth].s, '<') == NULL) {
                // Option ou nom de graphe trouvé
                printf("%s\n", words[depth].s);
              }
            }
          }
        }
      }
    }
  }

  fclose(manual);
}
