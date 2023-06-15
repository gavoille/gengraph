#include "common.h"
#include "cli_manual.h"


void Error(int errorCode, ...)
/* Affiche l'erreur et termine avec exit(). */
{
  static cstring const messages2[] = {
    [GGERR_UNKNOWN_OPTION] =
      "option ``%s`` non reconnue.",
    [GGERR_UNKNOWN_OPTION_WITHOUT_GRAPH] =
      "l'option ``%s`` n'existe pas ou requiert un graphe précédent.",
    [GGERR_UNKNOWN_PARAMETER] =
      "paramètre de ``%s`` non reconnu : ``%s``.",
    [GGERR_UNKNOWN_GRAPH_FAMILY] =
      "le terme ``%s`` ne correspond à aucun nom de graphe.",
    [GGERR_INVALID_RANGE] =
      "plage de valeurs incorrecte.",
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
    [GGERR_INVALID_VARIANT] =
      "numéro de variante (option ``-variant <v>``) incorrect : %d.",

    [GGERR_NOT_ENOUGH_MEMORY] =
      "espace mémoire insuffisant.",
    [GGERR_QUERY_STACK_FULL] =
      "cette version de l'application ne prend pas en charge l'empilement de plus de\n"
      "   %d requêtes de graphes (dépassement avec le paramètre n° %d « ``%s`` »).",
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
    [GGERR_NOT_GEOMETRIX_GRAPH] =
      "option définie seulement pour les graphes géométriques.",
    [GGERR_NO_COORDINATES_IN_GRAPH] =
      "tableau de coordonnées inexistant.",
    [GGERR_NO_EDGE_IN_GRAPH] =
      "le graphe doit comporter au moins une arête.",
    [GGERR_NO_FAST_VARIANT] =
      "la variante ``-fast`` n'est pas implémentée pour ce graphe.",
    [GGERR_CHECKONLY_WRONG_OPTION] =
      "l'option ``%s`` ne peut pas être appliquée à un graphe « checkonly ».",
    [GGERR_CHECKONLY_WRONG_CONSUMPTION] =
      "tentative de consommer un graphe « checkonly » autrement qu'avec une option ``-check`` ou ``-gen``.",
    [GGERR_NONEXISTING_VERTEX] =
      "sommet n'appartenant pas au graphe.",
    [GGERR_NONEXISTING_VERTEX_DFS_BFS] =
      "graphe vide ou DFS/BFS à partir d'un sommet non valide.",

    [GGERR_CANNOT_ACCESS_FILE] =
      "ouverture du fichier « %s » impossible.",
    [GGERR_WRONG_INPUT_FORMAT_AT] =
      "mauvais format du fichier d'entrée, à la position %ld : ``%s``.",
    [GGERR_INVALID_GRAPH_GROUP_FORMAT] =
      "format de famille de graphes invalide.",
    [GGERR_NO_GRAPH_FOUND] =
      "graphe(s) non trouvé(s).",
    [GGERR_VERTEX_NAME_OR_ID_TOO_BIG] =
      "nom ou identifiant de sommet trop grand.",
    [GGERR_NEGATIVE_VERTEX_ID] =
      "sommet de valeur négative dans le format simple.",

    [GGERR_CANNOT_OPEN_FILE] =
      "impossible d'ouvrir le fichier, veuillez indiquer la commande dans la variable d'environnement ``FILE_OPENER``.",
    [GGERR_CANNOT_OPEN_URL] =
      "impossible d'ouvrir le lien, veuillez indiquer la commande dans la variable d'environnement ``URL_OPENER``.",
    [GGERR_CANNOT_FORK_PROCESS] =
      "impossible de démarrer un autre programme (nécessaire pour ``%s``).",
    [GGERR_CANNOT_LAUNCH_PROGRAM] =
      "impossible de lancer le programme ``%s`` (introuvable, accès non autorisé…).",
    [GGERR_PROCESS_RETURN_CODE] =
      "processus enfant ``%s`` terminé avec le code d'erreur %d.",

    [GGERR_CANNOT_ACCESS_MANUAL] =
      "impossible d'ouvrir le manuel, veuillez réinstaller l'application.",
  };
  static cstring const messages[] = {
    // 0
      NULL,
      "paramètre de ``%s`` non reconnu : ``%s``.",
      "option ``%s`` non reconnue.",
      "espace mémoire insuffisant.",
      "cette version de l'application ne prend pas en charge l'empilement de plus de\n"
      "   %d requêtes de graphes (dépassement avec le paramètre n° %d « ``%s`` »).",
      "---- inutilisé ----",
      "---- inutilisé ----",
      "ouverture du fichier « %s » impossible.",
      "tableau de coordonnées inexistant.",
      "---- inutilisé ----",
    // 10
      "impossible d'ouvrir le lien, veuillez indiquer la commande dans la variable d'environnement ``URL_OPENER``.",
      "le graphe doit être connexe.",
      "---- inutilisé ----",
      "format de famille de graphes invalide.",
      "---- inutilisé ----",
      "graphe(s) non trouvé(s).",
      "plage de valeurs incorrecte.",
      "nom ou identifiant de sommet trop grand.",
      "le terme ``%s`` ne correspond à aucun nom de graphe.",
      "l'option ``%s`` n'existe pas ou requiert un graphe précédent.",
    // 20
      "nombre de couleurs dans la palette trop important.",
      "code inconnu dans la fonction ``%s``.",
      "sommet de valeur négative dans le format simple.",
      "---- inutilisé ----",
      "impossible d'ouvrir le fichier, veuillez indiquer la commande dans la variable d'environnement ``FILE_OPENER``.",
      "la variante ``-fast`` n'est pas implémentée pour ce graphe.",
      "impossible de démarrer un autre programme (nécessaire pour ``%s``).",
      "impossible de lancer le programme ``%s`` (introuvable, accès non autorisé…).",
      "mauvais format du fichier d'entrée, à la position %ld : ``%s``.",
      "l'option ``%s`` ne peut pas être appliquée à un graphe « checkonly ».",
    // 30
      "tentative de consommer un graphe « checkonly » autrement qu'avec une option ``-check`` ou ``-gen``.",
      "le graphe doit être simple et non orienté, essayez ``-check info``.",
      "opération ``%s`` non supportée pour un graphe non symétrique.",
      "dépassement arithmétique.",
      "processus enfant ``%s`` terminé avec le code d'erreur %d.",
      "impossible d'ouvrir le manuel, veuillez réinstaller l'application.",
      "le graphe doit comporter au moins une arête.",
      "sommet n'appartenant pas au graphe.",
      "la probabilité devrait être dans l'intervalle [0 ; 1].",
      "schéma de routage non reconnu : ``%s``.",
    // 40
      "fonction de hachage non reconnue : ``%s``.",
      "scénario non reconnu : ``%s``.",
      "nombre de côtés du polygone incorrect.",
      "---- inutilisé ----",
      "option définie seulement pour les graphes géométriques.",
      "signature incorrecte dans le paramètre de ``-xy surface``.",
      "l'entier ne doit pas dépasser ``INT_MAX`` (%s fourni).",
      "---- inutilisé ----",
      "graphe vide ou DFS/BFS à partir d'un sommet non valide.",
      "---- inutilisé ----",
    // 50
      "numéro de variante (option ``-variant <v>``) incorrect : %d.",
  };
  assert(1 <= errorCode && errorCode < ARRAY_SIZE(messages));
  parser_buf buf;
  int pos = 0;
  pos += sprintf(buf.s + pos, "(!)*'*Erreur :*'*(!) ");
  va_list argPtr;
  va_start(argPtr, errorCode);
  pos += vsprintf(buf.s + pos, messages[errorCode], argPtr);
  va_end(argPtr);
  pos += sprintf(buf.s + pos, "\n");
  fprintf(stderr, "%s", cli_preprocessor(buf.s).s);
}
