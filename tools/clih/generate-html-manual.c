#include <clih/clih.h>

#include <stdlib.h>


int main(int argc, char const * const argv[])
{
  if (argc < 4) {
    printf("Usage: %s <template.html> <manual.txt> <history.txt>\n", argv[0]);
    exit(EXIT_FAILURE);
  }
  FILE * template = fopen(argv[1], "rb"),
    * manual = fopen(argv[2], "rb"),
    * history = fopen(argv[3], "rb");
  if (template == NULL || manual == NULL || history == NULL) {
    printf("Cannot read input files\n");
    exit(EXIT_FAILURE);
  }

  Clih_contentsTitle = "SOMMAIRE";
  Clih_printHtmlManual(template, manual, history);

  fclose(template);
  fclose(manual);
  fclose(history);
}
