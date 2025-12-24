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

  Clih_specialTexts[CLIH_TEXT_CONTENTS_TITLE] = "SOMMAIRE";
  Clih_specialTexts[CLIH_TEXT_PREVIOUS_LINK_TOOLTIP] = "Revenir au lien précédent";
  Clih_specialTexts[CLIH_TEXT_NEXT_LINK_TOOLTIP] = "Repartir à la position suivante";
  Clih_printHtmlManual(template, manual, history);

  fclose(template);
  fclose(manual);
  fclose(history);
}
