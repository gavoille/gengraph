#include "common.h"

#include <stdarg.h>

#include <unistd.h>

#include <clih.h>


void Error(int errorCode, ...)
/*
  Affiche l'erreur avec fprintf(stderr, texte, ...).
  Les bons paramètres doivent être fournis (sinon, plantage).
*/
{
  static cstring const messages[] = {
    [GGERR_UNKNOWN_OPTION] =
      "option ``%s`` non reconnue. Utilisez ``-list`` pour avoir la liste.",
    [GGERR_UNKNOWN_SUBOPTION] =
      "paramètre de ``%s`` non reconnu : ``%s``.",
    [GGERR_UNKNOWN_GRAPH_CLASS] =
      "le terme ``%s`` ne correspond à aucun nom de graphe reconnu.",
    [GGERR_REQUIRES_GRAPH] =
      "``%s`` requiert un graphe précédent.",
    [GGERR_REQUIRES_MORE_GRAPHS] =
      "il n'y a pas assez de graphes sur la pile ou dans le groupe pour ``%s`` (%d < %d).",
    [GGERR_REQUIRES_MORE_TESTS] =
      "trop peu de tests ont été définis pour le test ``%s`` (%d < %d).",
    [GGERR_MISSING_PARAMETER_SEE_HELP] =
      "paramètre ``%s`` manquant. Voici l'aide sur la commande.",
    [GGERR_INVALID_VALUE_SEE_HELP] =
      "paramètre ``%s``, valeur ``%s`` invalide. Voici l'aide sur la commande.",
    [GGERR_INVALID_VALUES_SEE_HELP] =
      "paramètres ``%s``, valeurs ``%s`` invalides. Voici l'aide sur la commande.",
    [GGERR_INVALID_LIST_SEE_HELP] =
      "liste invalide, terminée à l'argument n° %d. Voici l'aide sur la commande.",
    [GGERR_INVALID_KEYWORD_SEE_HELP] =
      "mot clef ``%s`` invalide. Voici l'aide sur la commande.",
    [GGERR_INVALID_PARAMETER] =
      "paramètre incorrect.",
    [GGERR_INVALID_INTSEL_COMP] =
      "composant n° %d « ``%s`` » invalide dans le sélecteur d'entiers.",
    [GGERR_INVALID_PROBA] =
      "commande ``%s`` : la probabilité devrait être dans l'intervalle [0, 1].",
    [GGERR_INVALID_POLYGON_SIDES] =
      "nombre de côtés du polygone incorrect.",
    [GGERR_INVALID_VARIANT_NUM] =
      "numéro de variante ``%d`` incorrect pour la commande ``%s%s``.",
    [GGERR_INVALID_XY_SURFACE] =
      "signature incorrecte dans le paramètre de ``-xy surface``.",
    [GGERR_INVALID_CHRONO_NUM] =
      "numéro de chronomètre incorrect.",
    [GGERR_NO_OPEN_BLOCK] =
      "aucun bloc n'est ouvert pour ``%s``.",
    [GGERR_OPEN_BLOCKS_LIMIT] =
      "seulement %d blocs peuvent être ouverts à la fois.",
    [GGERR_TOO_MANY_PARAMETERS] =
      "nombre de paramètres trop grand pour ``%s%s``.",
    [GGERR_INT_IS_ZERO] =
      "le paramètre ``%s`` de ``%s%s`` doit être non nul.",
    [GGERR_INT_NEGATIVE_OR_ZERO] =
      "le paramètre ``%s`` de ``%s%s`` doit être strictement positif (``%d`` fourni).",
    [GGERR_FLOAT_NEGATIVE_OR_ZERO] =
      "le paramètre ``%s`` de ``%s%s`` doit être strictement positif (``%lg`` fourni).",
    [GGERR_NONGRAPHICAL_DEGREES_SEQ] =
      "la séquence de degrés n'est pas graphique.",
    [GGERR_VERTEX_NAME_OR_ID_TOO_BIG] =
      "nom ou identifiant de sommet trop grand.",
    [GGERR_NONINJECTIVE_REL_C] =
      "il faut C⁻¹ injective, soit aᵢ·i + bᵢ ≡ 0 (mod k) pour tous les i.",
    [GGERR_NEGATIVE_ID] =
      "les identifiants doivent être des entiers positifs (``%d`` fourni).",
    [GGERR_NO_MATCHING_QUERY] =
      "aucune requête ne correspond, pour la commande ``%s`` (argument n° %d) et le test ``%s``.",
    [GGERR_INVALID_ON_INITIALIZED] =
      "option ``%s`` invalide sur le graphe ''%s%s'', car il a déjà été initialisé.",
    [GGERR_INVALID_TESTS_STACK_SIZE] =
      "à l'argument ``%s`` (n° %d), la pile de tests devrait contenir exactement %d test mais en contient %d.",
    [GGERR_INVALID_TEST_OR_PROP] =
      "test ou propriété inexistant : « ``%s`` » (argument n° %d).",
    [GGERR_NEEDS_GISO] =
      "l'opération ''%s%s'' ne peut s'appliquer qu'à un isomorphisme.",

    [GGERR_NOT_ENOUGH_MEMORY] =
      "espace mémoire insuffisant.",
    [GGERR_STACK_FULL] =
      "cette version de l'application ne prend pas en charge l'empilement de plus de "
        "%d requêtes de graphes, séparateurs de groupes ou tests "
        "(dépassement avec l'argument n° %d « ``%s`` »).",
    [GGERR_ARITHMETIC_OVERFLOW] =
      "dépassement arithmétique.",
    [GGERR_INVALID_FUNCTION_CODE] =
      "code inconnu dans la fonction ``%s``.",
    [GGERR_INIT_WEIGHTS_FAILED] =
      "échec de l'initialisation des valeurs des arêtes pour ``%s``.",
    [GGERR_UNKNOWN_ERROR] =
      "erreur inconnue…",

    [GGERR_NOT_CONNECTED_GRAPH] =
      "le graphe doit être connexe, tous les sommets doivent être accessibles depuis le sommet %d.",
    [GGERR_NOT_SYMMETRIC_GRAPH] =
      "opération ``%s`` non supportée pour un graphe non symétrique.",
    [GGERR_NOT_SIMPLE_UNDIRECTED_GRAPH] =
      "le graphe doit être simple et non orienté, essayez ``-check info``.",
    [GGERR_NOT_GEOMETRIC_GRAPH] =
      "option ``%s`` définie seulement pour les graphes géométriques.",
    [GGERR_NO_EDGE_IN_GRAPH] =
      "le graphe doit comporter au moins une arête.",
    [GGERR_STORE_REQUIRED] =
      "le graphe doit être préalablement stocké pour ''%s%s'', précédez-le de ``-store``.",
    [GGERR_NONEXISTING_VERTEX] =
      "sommet n'appartenant pas au graphe.",
    [GGERR_NONEXISTING_VERTEX_DFS_BFS] =
      "DFS/BFS à partir d'un sommet non valide.",

    [GGERR_REQUIRES_OPEN_GROUP] =
      "la commande ``%s`` (argument n° %d) requiert un groupe ouvert, sans sous-groupe.",
    [GGERR_OPEN_GROUP_DESTROYED] =
      "le début d'un groupe encore ouvert a été dépassé suite à l'exécution de la commande ``%s`` (argument n° %d).",
    [GGERR_REQUIRES_CLOSED_GROUP] =
      "la commande ``%s`` (argument n° %d) requiert un groupe fermé.",

    [GGERR_CANNOT_ACCESS_FILE] =
      "ouverture du fichier « %s » impossible.",
    [GGERR_CANNOT_WRITE_TO_FILE] =
      "écriture dans le fichier « %s » impossible.",
    [GGERR_WRONG_INPUT_FORMAT_AT] =
      "mauvais format de la description, à la position %ld : ``%s``.",
    [GGERR_WRONG_INPUT_AT_END] =
      "mauvais format de la description : un délimiteur n'est pas fermé à la fin.",
    [GGERR_INVALID_GRAPH_GROUP_FORMAT] =
      "format de groupe de graphes invalide.",
    [GGERR_NO_GRAPH_FOUND] =
      "graphe(s) non trouvé(s).",
    [GGERR_NON_ASCII_PRINTABLE_DATA] =
      "la description contient un caractère non ASCII ou non imprimable à la position %ld (``\\x%02X``).",
    [GGERR_INVALID_FORMAT_FOR_GROUP] =
      "format de sortie invalide pour un groupe.",
    [GGERR_INVALID_FORMAT_FOR_STDOUT] =
      "format invalide pour la sortie standard.",

    [GGERR_SYNTAX_IDENTIFIER_OR_NUMBER] =
      "``%s`` : identifiant ou nombre attendu à la position %zu. Obtenu : ``%s``.",
    [GGERR_SYNTAX_COMPARATOR] =
      "``%s`` : opérateur de comparaison attendu à la position %zu. Obtenu : ``%s``.",
    [GGERR_SYNTAX_CLOSING_SQ_BRK] =
      "``%s`` : crochet fermant attendu à la position %zu. Obtenu : ``%s``.",
    [GGERR_SYNTAX_CLOSING_PAR] =
      "``%s`` : parenthèse fermante attendue à la position %zu. Obtenu : ``%s``.",
    [GGERR_SYNTAX_EXPRESSION] =
      "``%s`` : expression attendue à la position %zu. Obtenu : ``%s``.",
    [GGERR_SYNTAX_FUNCTION_PROTOTYPE] =
      "``%s`` : prototype de fonction attendu à la position %zu. Obtenu : ``%s``.",
    [GGERR_SYNTAX_EQUALS_SIGN] =
      "``%s`` : signe égal attendu à la position %zu. Obtenu : ``%s``.",
    [GGERR_SYNTAX_EOF] =
      "``%s`` : fin de fichier attendue à la position %zu. Obtenu : ``%s``.",
    [GGERR_NO_SUCH_INITIAL_PROTOTYPE] =
      "``%s`` : fonction initiale ``%s`` à %d argument(s) non trouvée dans la définition.",
    [GGERR_NO_SUCH_PROTOTYPE_AT] =
      "``%s`` : à la position %zu, fonction ``%s`` non trouvée dans la définition.",
    [GGERR_NO_SUCH_VARIABLE] =
      "``%s`` : position %zu, variable ``%s`` non trouvée.",
    [GGERR_EXPRESSION_DIV_BY_ZERO] =
      "``%s`` : division par zéro à la position %zu, opérateur ``%s``.",
    [GGERR_CALL_IN_GUARD] =
      "``%s`` : appel de fonction à la position %zu, interdit dans une garde.",

    [GGERR_CANNOT_OPEN_FILE] =
      "impossible d'ouvrir le fichier, veuillez indiquer la commande à utiliser dans la variable d'environnement ``FILE_OPENER``.",
    [GGERR_CANNOT_OPEN_URL] =
      "impossible d'ouvrir le lien, veuillez indiquer la commande à utiliser dans la variable d'environnement ``URL_OPENER``.",
    [GGERR_CANNOT_FORK_PROCESS] =
      "impossible de démarrer un autre programme (nécessaire pour ``%s``).",
    [GGERR_CANNOT_LAUNCH_PROGRAM] =
      "impossible de lancer le programme ``%s`` (causes possibles : introuvable, accès non autorisé, pas d'API de lancement…).",
    [GGERR_PROCESS_RETURN_CODE] =
      "processus enfant ``%s`` terminé avec le code d'erreur %d.",

    [GGERR_CANNOT_ACCESS_MANUAL] =
      "impossible d'ouvrir le manuel, veuillez réinstaller l'application.",
    [GGERR_HELP_SECTION_NOT_FOUND] =
      "argument incorrect. Aide sur ``%s`` non trouvée.",
    [GGERR_PARAMETER_HAS_NO_HELP_SECTION] =
      "le paramètre ``%s`` n'a pas de section à son nom. Voici l'aide d'une section supérieure.",
    [GGERR_MANUAL_HAS_NO_VERSION_INFO] =
      "impossible de trouver le numéro de version dans le manuel. Veuillez réinstaller l'application.",
  };
  Clih_updateWinSize(STDERR_FILENO);
  Clih_ParserBuf buf;
  sprintf(buf.s, "(!)**Erreur :**(!) %s", take_if_present(messages, errorCode, messages[GGERR_UNKNOWN_ERROR]));
  va_list argPtr;
  va_start(argPtr, errorCode);
  vfprintf(stderr, Clih_formatAndWrap(buf.s).s, argPtr);
  va_end(argPtr);
  fprintf(stderr, "\n");
}


void Warning(int warnCode, ...)
/* Comme Error() mais pour un avertissement. */
{
  static cstring const messages[] = {
    [GGWARN_NOTHING] =
      "rien.",
    [GGWARN_QUITTING] =
      "arrêt brutal causé par l'option ``%s``.",
    [GGWARN_EXECUTABLE_PATH_NOT_RELATIVE] =
      "le programme est compilé pour utiliser des chemins de dossiers relatifs pour trouver ses fichiers de données, "
        "mais il est impossible de trouver dans quel dossier il se trouve lui-même "
        "(aucun / ni \\ dans son chemin d'exécution). "
        "Les fichiers seront cherchés dans « %s ».",
    [GGWARN_CHANGELOG_NOT_FOUND] =
      "impossible d'ouvrir l'historique, il est conseillé de réinstaller l'application.",
    [GGWARN_MISSING_BLOCK_CLOSING] =
      "%d bloc(s) ``{ }`` n'a ou n'ont pas été fermé(s) sur la ligne de commande.",
    [GGWARN_MISSING_GROUP_CLOSING] =
      "%d groupe(s) ``[ ]`` n'a ou n'ont pas été fermé(s) sur la ligne de commande.",
  };
  Clih_updateWinSize(STDERR_FILENO);
  Clih_ParserBuf buf;
  sprintf(buf.s, "/!\\**Avertissement :**/!\\ %s", take_if_present(messages, warnCode, messages[GGWARN_NOTHING]));
  va_list argPtr;
  va_start(argPtr, warnCode);
  vfprintf(stderr, Clih_formatAndWrap(buf.s).s, argPtr);
  va_end(argPtr);
  fprintf(stderr, "\n");
}
