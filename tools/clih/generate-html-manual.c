#include <clih.h>

#include <stdlib.h>


int main(int argc, char const * const argv[])
{
  if (argc < 4) {
    printf("Usage: %s <template.html> <manual.txt> <changelog.txt>\n", argv[0]);
    exit(EXIT_FAILURE);
  }
  FILE * template = fopen(argv[1], "rb"),
    * manual = fopen(argv[2], "rb"),
    * changelog = fopen(argv[3], "rb");
  if (template == NULL || manual == NULL || changelog == NULL) {
    printf("Cannot read input files\n");
    exit(EXIT_FAILURE);
  }

  Clih_htmlIndentation = "  ";
  Clih_changelogVersionsHeadingLevel = 3;
  Clih_singleLetterVariables = true;
  Clih_showSyntaxErrors = true;

  Clih_specialTexts[CLIH_TEXT_LANG] = "fr";
  Clih_specialTexts[CLIH_TEXT_META_AUTHOR] = "Cyril Gavoille et les contributeurs de GenGraph";
  Clih_specialTexts[CLIH_TEXT_META_DESCRIPTION] = "Manuel de GenGraph";
  Clih_specialTexts[CLIH_TEXT_META_KEYWORDS] =
    "générateur, théorie des graphes, algorithme, automatique, classe de graphe, famille de graphe, "
      "groupe, opération, filtre, propriété, test, tri";
  Clih_specialTexts[CLIH_TEXT_TOC_TITLE] = "SOMMAIRE";
  Clih_specialTexts[CLIH_TEXT_PREVIOUS_LINK_TOOLTIP] = "Revenir au lien précédent";
  Clih_specialTexts[CLIH_TEXT_NEXT_LINK_TOOLTIP] = "Repartir à la position suivante";
  Clih_specialTexts[CLIH_TEXT_FILTER_FIELD] = "Filtrer…";

  Clih_printHtmlManual(template, manual, changelog);

  fclose(template);
  fclose(manual);
  fclose(changelog);
}
