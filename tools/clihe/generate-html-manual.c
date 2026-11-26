#include <clihe.h>

#include <handymacros.h>


int main(int argc, char * argv[])
{
  hm_init_std_streams();

  if (argc < 4) {
    printf("Usage: %s <template.html> <manual.txt> <changelog.txt>\n", argv[0]);
    exit(EXIT_FAILURE);
  }
  HM_IStream * template = hm_open_i_file(argv[1], false),
    * manual = hm_open_i_file(argv[2], false),
    * changelog = hm_open_i_file(argv[3], false);
  if (template == NULL || manual == NULL || changelog == NULL) {
    printf("Cannot read input files\n");
    exit(EXIT_FAILURE);
  }

  Clihe_changelogVersionsHeadingLevel = 3;
  Clihe_singleLetterVariables = true;
  Clihe_showSyntaxErrors = true;

  Clihe_specialTexts[CLIHE_TEXT_LANG] = "fr";
  Clihe_specialTexts[CLIHE_TEXT_META_AUTHOR] = "Cyril Gavoille et les contributeurs de GenGraph";
  Clihe_specialTexts[CLIHE_TEXT_META_DESCRIPTION] = "Manuel de GenGraph";
  Clihe_specialTexts[CLIHE_TEXT_META_KEYWORDS] =
    "générateur, théorie des graphes, algorithme, automatique, classe de graphe, famille de graphe, "
      "groupe, opération, filtre, propriété, test, tri";
  Clihe_specialTexts[CLIHE_TEXT_TOC_TITLE] = "SOMMAIRE";
  Clihe_specialTexts[CLIHE_TEXT_PREVIOUS_LINK_TOOLTIP] = "Revenir au lien précédent";
  Clihe_specialTexts[CLIHE_TEXT_NEXT_LINK_TOOLTIP] = "Repartir à la position suivante";
  Clihe_specialTexts[CLIHE_TEXT_FILTER_FIELD] = "Filtrer…";

  Clihe_printHtmlManual(hm_stdout, template, manual, changelog);

  hm_i_close(template);
  hm_i_close(manual);
  hm_i_close(changelog);
}
