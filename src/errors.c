#include "common.h"
#include "cli.h"
#include "cli_manual.h"


void Error(int errorCode, ...)
/*
  Affiche l'erreur avec fprintf(stderr, texte, ...).
  Les bons paramètres doivent être fournis.
*/
{
  static cstring const messages[] = {
    [GGERR_UNKNOWN_OPTION] =
      "option ``%s`` non reconnue. Utilisez ``-list`` pour avoir la liste.",
    [GGERR_UNKNOWN_SUBOPTION] =
      "paramètre de ``%s`` non reconnu : ``%s``.",
    [GGERR_UNKNOWN_GRAPH_CLASS] =
      "le terme ``%s`` ne correspond à aucun nom de graphe.",
    [GGERR_REQUIRES_GRAPH] =
      "``%s`` requiert un graphe précédent.",
    [GGERR_REQUIRES_MORE_GRAPHS] =
      "il n'y a pas assez de graphes sur la pile pour ``%s`` (%d > %d).",
    [GGERR_REQUIRES_MORE_TESTS] =
      "trop peu de tests ont été définis pour le test ``%s`` (%d > %d).",
    [GGERR_MISSING_PARAMETER_SEE_HELP] =
      "paramètre ``%s`` manquant. Voici l'aide correspondante.",
    [GGERR_INVALID_VALUE_SEE_HELP] =
      "valeur invalide ``%s`` pour le paramètre ``%s``. Voici l'aide correspondante.",
    [GGERR_INVALID_VALUES_SEE_HELP] =
      "valeurs invalides ``%s`` pour les paramètres ``%s``. Voici l'aide correspondante.",
    [GGERR_INVALID_PARAMETER] =
      "paramètre incorrect.",
    [GGERR_INVALID_INTSEL_COMP] =
      "composant n° %d « ``%s`` » invalide dans le sélecteur d'entiers.",
    [GGERR_INVALID_PROBA] =
      "la probabilité devrait être dans l'intervalle [0 ; 1].",
    [GGERR_INVALID_ROUTING_SCHEME] =
      "schéma de routage non reconnu : ``%s``.",
    [GGERR_INVALID_HASH_FUNCTION] =
      "fonction de hachage non reconnue : ``%s``.",
    [GGERR_INVALID_SCENARIO] =
      "scénario non reconnu : ``%s``.",
    [GGERR_INVALID_POLYGON_SIDES] =
      "nombre de côtés du polygone incorrect.",
    [GGERR_INVALID_VARIANT_NUM] =
      "numéro de variante (option ``%s``) incorrect : %d.",
    [GGERR_INVALID_XY_SURFACE] =
      "signature incorrecte dans le paramètre de ``-xy surface``.",
    [GGERR_INVALID_CHRONO_NUM] =
      "numéro de chronomètre incorrect.",
    [GGERR_INVALID_LABEL] =
      "nom d'étiquette ``%s`` invalide, doit être un entier entre 1 et %d.",
    [GGERR_UNDEFINED_LABEL] =
      "étiquette ``@%d`` non définie.",
    [GGERR_TOO_MANY_PARAMETERS] =
      "nombre de paramètres trop grand pour ``%s``.",
    [GGERR_INT_ABOVE_INT_MAX] =
      "l'entier ne doit pas dépasser ``INT_MAX`` (%s fourni).",
    [GGERR_NONGRAPHICAL_DEGREES_SEQ] =
      "la séquence de degrés n'est pas graphique.",
    [GGERR_VERTEX_NAME_OR_ID_TOO_BIG] =
      "nom ou identifiant de sommet trop grand.",
    [GGERR_NONINJECTIVE_REL_C] =
      "il faut C⁻¹ injective, soit aᵢ·i + bᵢ ≡ 0 (mod k) pour tous les i.",
    [GGERR_FOR_CHECK_NOT_FOR_ALGO] =
      "``-algo %s`` n'existe pas, cet algorithme ne peut être exécuté qu'avec ``-check``.",
    [GGERR_NEGATIVE_ID] =
      "les identifiants doivent être des entiers positifs (``%d`` fourni).",
    [GGERR_NO_MATCHING_QUERY] =
      "aucune requête ne correspond, pour l'instruction ``%s`` (paramètre n° %d) et le test ``%s``.",

    [GGERR_NOT_ENOUGH_MEMORY] =
      "espace mémoire insuffisant.",
    [GGERR_QUERY_STACK_FULL] =
      "cette version de l'application ne prend pas en charge l'empilement de plus de "
      xstr(Q_STACK_LEN) " requêtes de graphes (dépassement avec le paramètre n° %d « ``%s`` »).",
    [GGERR_PALETTE_TOO_LONG] =
      "nombre de couleurs dans la palette trop important.",
    [GGERR_ARITHMETIC_OVERFLOW] =
      "dépassement arithmétique.",
    [GGERR_INVALID_FUNCTION_CODE] =
      "code inconnu dans la fonction ``%s``.",

    [GGERR_NOT_CONNECTED_GRAPH] =
      "le graphe doit être connexe.",
    [GGERR_NOT_SYMMETRIC_GRAPH] =
      "opération ``%s`` non supportée pour un graphe non symétrique.",
    [GGERR_NOT_SIMPLE_UNDIRECTED_GRAPH] =
      "le graphe doit être simple et non orienté, essayez ``-check info``.",
    [GGERR_NOT_GEOMETRIC_GRAPH] =
      "option ``%s`` définie seulement pour les graphes géométriques.",
    [GGERR_NO_COORDINATES_IN_GRAPH] =
      "tableau de coordonnées inexistant.",
    [GGERR_NO_EDGE_IN_GRAPH] =
      "le graphe doit comporter au moins une arête.",
    [GGERR_NO_FAST_VARIANT] =
      "le graphe ''%s'' n'a pas de variante ``-fast``.",
    [GGERR_INITONLY_WRONG_OPTION] =
      "l'option ``%s`` ne peut pas être appliquée à un graphe en mode « initialisation seulement ».",
    [GGERR_NONEXISTING_VERTEX] =
      "sommet n'appartenant pas au graphe.",
    [GGERR_NONEXISTING_VERTEX_DFS_BFS] =
      "graphe vide ou DFS/BFS à partir d'un sommet non valide.",

    [GGERR_CANNOT_ACCESS_FILE] =
      "ouverture du fichier « %s » impossible.",
    [GGERR_WRONG_INPUT_FORMAT_AT] =
      "mauvais format de la description, à la position %ld : ``%s``.",
    [GGERR_WRONG_INPUT_AT_END] =
      "mauvais format de la description : un délimiteur n'est pas fermé à la fin.",
    [GGERR_INVALID_GRAPH_GROUP_FORMAT] =
      "format de groupe de graphes invalide.",
    [GGERR_NO_GRAPH_FOUND] =
      "graphe(s) non trouvé(s).",
    [GGERR_NON_ASCII_PRINTABLE_DATA] =
      "la description contient un caractère non ASCII ou non imprimable à la position %ld (``\\x%02X``).",

    [GGERR_CANNOT_OPEN_FILE] =
      "impossible d'ouvrir le fichier, veuillez indiquer la commande à utiliser dans la variable d'environnement ``FILE_OPENER``.",
    [GGERR_CANNOT_OPEN_URL] =
      "impossible d'ouvrir le lien, veuillez indiquer la commande à utiliser dans la variable d'environnement ``URL_OPENER``.",
    [GGERR_CANNOT_FORK_PROCESS] =
      "impossible de démarrer un autre programme (nécessaire pour ``%s``).",
    [GGERR_CANNOT_LAUNCH_PROGRAM] =
      "impossible de lancer le programme ``%s`` (causes possibles : introuvable, accès non autorisé…).",
    [GGERR_PROCESS_RETURN_CODE] =
      "processus enfant ``%s`` terminé avec le code d'erreur %d.",

    [GGERR_CANNOT_ACCESS_MANUAL] =
      "impossible d'ouvrir le manuel, veuillez réinstaller l'application.",
    [GGERR_HELP_SECTION_NOT_FOUND] =
      "argument incorrect. Aide sur ``%s`` non trouvée.",
    [GGERR_PARAMETER_HAS_NO_HELP_SECTION] =
      "le paramètre ``%s`` n'a pas de section à son nom. Voici l'aide d'une section supérieure.",
    [GGERR_NO_GRAPH_IN_MANUAL] =
      "aucun graphe n'a été trouvé dans le manuel. Veuillez réinstaller l'application.",
    [GGERR_MANUAL_HAS_NO_VERSION_INFO] =
      "impossible de trouver le numéro de version dans le manuel. Veuillez réinstaller l'application.",
  };
  assert(errorCode < ARRAY_SIZE(messages) && messages[errorCode] != NULL);
  ioctl(STDERR_FILENO, TIOCGWINSZ, &win_size);
  parser_buf buf;
  int pos = 0;
  pos += sprintf(buf.s + pos, "(!)*'*Erreur :*'*(!) ");
  va_list argPtr;
  va_start(argPtr, errorCode);
  pos += vsprintf(buf.s + pos, messages[errorCode], argPtr);
  va_end(argPtr);
  fprintf(stderr, "%s\n", cli_preprocess_with_wrap(buf.s).s);
}
