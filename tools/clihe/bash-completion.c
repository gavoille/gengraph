#include <clihe.h>

#include <stdlib.h>


int main(int argc, char const * const argv[])
{
  if (getenv("COMP_LINE") == NULL || argc <= 1) {
    fprintf(stderr, "Usage: COMP_LINE='gengraph ...' %s <path-to-manual>\n", argv[0]);
    exit(EXIT_FAILURE);
  }

  FILE * manual = fopen(argv[1], "rb");
  if (manual == NULL) exit(EXIT_FAILURE);

  Clihe_singleLetterVariables = true;

  char const * cmd = getenv("COMP_LINE"), * cursorPosStr = getenv("COMP_POINT");
  int cursorPos = cursorPosStr == NULL ? 0 : atoi(cursorPosStr);
  char cmdBuf[cursorPos + 1];
  if (cursorPosStr != NULL && cmd[cursorPos] != '\0') {
    sprintf(cmdBuf, "%.*s", cursorPos, cmd);
    cmd = cmdBuf;
  }

  Clihe_printCompletion(manual, cmd);

  fclose(manual);
}
