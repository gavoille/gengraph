#include <clihe.h>

#include <handymacros.h>


int main(int argc, char * argv[])
{
  hm_init_std_streams();

  char const * cmd = getenv("COMP_LINE");
  if (cmd == NULL || argc <= 1) {
    fprintf(stderr, "Usage: COMP_LINE='gengraph ...' %s <path-to-manual>\n", argv[0]);
    exit(EXIT_FAILURE);
  }

  HM_IStream * manual = hm_open_i_file(argv[1], false);
  if (manual == NULL) exit(EXIT_FAILURE);

  Clihe_singleLetterVariables = true;

  char const * cursorPosStr = getenv("COMP_POINT");
  int cursorPos = cursorPosStr == NULL ? 0 : atoi(cursorPosStr);
  char cmdBuf[cursorPos + 1];
  if (cursorPosStr != NULL && cmd[cursorPos] != '\0') {
    sprintf(cmdBuf, "%.*s", cursorPos, cmd);
    cmd = cmdBuf;
  }

  Clihe_printCompletion(hm_stdout, manual, cmd);

  hm_i_close(manual);
}
