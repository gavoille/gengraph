#include "cli.h"
#include "cli_manual.h"
#include "settings.h"
#include "graph_output.h"

#include <unistd.h>
#include <sys/time.h>


cli_data CLI = {};


/*
  Effacer :
    \ec   -> réinitialiser (effacer) complètement la console (comme clear)
    \e[2J -> écrire un écran de lignes vides
    \e[K  -> effacer la fin de la ligne

  Déplacer le curseur :
    \e[H        -> tout en haut à gauche
    \e[<n><dir> -> de n cases dans la direction dir
    Directions : A -> haut ; B -> bas ; C -> droite ; D -> gauche

  Mise en forme :
    \e[<1>;<2>;...;<n>m
    Possibilités : <mode> entre 0 et 9 ; <cible><couleur> avec couleur entre 0 et 7
    Cibles : 3 -> texte ; 4 -> fond
    Commandes Bash pour tout voir :
      for i in `seq 0 9`; do
        printf '\\e['$i'm -> \e['$i'mHello, World!\e[0m\t\t'
        printf '\\e[33;40;'$i'm -> \e[33;40;'$i'mHello, World!\e[0m\n'
      done
      for i in `seq 0 7`; do
        printf '\\e[3'$i'm -> \e[3'$i'mHello, World!\e[0m\t\t'
        printf '\\e[4'$i'm -> \e[4'$i'mHello, World!\e[0m\n'
      done

  Tableaux :
    ┌┬┬─┐
    ├┼┤ │
    └┴┴─┘
*/


void FatalError(int errorCode, ...)
/* Affiche l'erreur et termine avec exit() */
{
  static cstring const messages[] = {
      NULL,
    // 1
      "paramètre de -xy non reconnu.",
      "option « %s » non reconnue.",
      "espace mémoire insuffisant.",
      "---- inutilisé ----",
      "format de sortie inconnu.",
      "paramètre incorrect.",
      "ouverture du fichier « %s » impossible.",
      "tableau de coordonnées inexistant.",
      "paramètre de -vcolor non reconnu.",
      "---- inutilisé ----",
    // 11
      "le graphe doit être connexe.",
      "paramètre de -check non reconnu.",
      "format de famille de graphes invalide.",
      "paramètre de -filter non reconnu.",
      "graphe(s) non trouvé(s).",
      "plage de valeurs incorrecte.",
      "nom ou identifiant de sommet trop grand.",
      "le mot « %s » ne correspond à aucun nom de graphe.",
      "nom de graphe absent ou erreur dans les paramètres.",
      "nombre de couleurs dans la palette trop important.",
    // 21
      "code inconnu dans la fonction SortInt().",
      "sommet de valeur négative dans le format standard.",
      "code inconnu dans la fonction routing_test().",
      "option -visu incompatible avec -format no.",
      "la variante -fast n'est pas implémentée pour ce graphe.",
      "---- inutilisé ----",
      "plusieurs options -check sur la ligne de commande.",
      "mauvais format du fichier d'entrée.",
      "loadc et -not/-permute sont incompatibles.",
      "loadc devrait être suivi d'une option -check.",
    // 31
      "le graphe doit être simple et non orienté, essayez -check info.",
      "problème dans la génération du graphe.",
      "dépassement arithmétique.",
      "---- inutilisé ----",
      "impossible d'ouvrir le manuel, veuillez réinstaller l'application.",
      "le graphe doit comporter au moins une arête.",
      "sommet n'appartenant pas au graphe.",
      "la probabilité devrait être dans l'intervalle [0,1].",
      "schéma de routage non reconnu.",
      "fonction de hachage non reconnue.",
    // 41
      "scénario non reconnu.",
      "nombre de côtés du polygone incorrect.",
      "paramètre de -norm non reconnu.",
      "option définie seulement pour les graphes géométriques.",
      "signature incorrecte dans le paramètre de -xy surface.",
      "l'entier ne doit pas dépasser INT_MAX.",
      "algorithme non implémenté.",
      "graphe vide ou dfs()/bfs() à partir d'un sommet non valide.",
      "paramètre de -dot non reconnu.",
      "la variante qui s'applique (option -variant v) n'est pas valide.",
    // 51
      "plusieurs options -dot attr sur la ligne de commande.",
      "plusieurs options -variant sur la ligne de commande.",
  };
  cstring msg = 1 <= errorCode && errorCode < ARRAY_SIZE(messages) ? // normalement toujours vrai
    messages[errorCode] : "?!code d'erreur inconnu!?";
  fprintf(stderr, "\33[31;1mErreur :\33[0m ");
  va_list argPtr;
  va_start(argPtr, errorCode);
  vfprintf(stderr, msg, argPtr);
  va_end(argPtr);
  fprintf(stderr, "\n");
  exit(EXIT_FAILURE);
}


cmd_string GetDataFilePath(cstring filename)
/* Obtient le chemin vers un fichier de données du programme */
{
  extern cstring PATH_TO_ROOT, DATA_PATH;
  extern bool PATHS_ARE_RELATIVE;
  cmd_string filePath;
  if (PATHS_ARE_RELATIVE) {
    cstring lastSep = strrchr(CLI.argv[0], '/');
    if (lastSep == NULL) {
      lastSep = strrchr(CLI.argv[0], '\\');
    }
    if (lastSep != NULL) {
      snprintf(filePath.s, CMDMAX, "%.*s/%s/%s/%s", (int)(lastSep - CLI.argv[0]), CLI.argv[0], PATH_TO_ROOT, DATA_PATH, filename);
      return filePath;
    }
    static bool alreadyWarned = false;
    if (!alreadyWarned) {
      fprintf(stderr, "\33[33;1mAvertissement :\33[0m Le programme est compilé pour utiliser des chemins de dossiers relatifs\n"
        "   pour trouver ses fichiers de données, mais il est impossible de trouver\n"
        "   dans quel dossier il se trouve lui-même.\n"
        "   Les fichiers seront cherchés dans « %s ».\n", DATA_PATH);
      alreadyWarned = true;
    }
  }
  snprintf(filePath.s, CMDMAX, "%s/%s", DATA_PATH, filename);
  return filePath;
}


void _SetPrintToLess(int nbOpenFiles, FILE * openFiles[])
/* Essaie d'exécuter less pour afficher la sortie */
{
  int pipeFd[2];
  pipe(pipeFd);
  if (fork() != 0) {
    // Processus père, qui a la main sur le terminal
    dup2(pipeFd[0], STDIN_FILENO);
    close(pipeFd[0]);
    close(pipeFd[1]);
    for (int fileNum = 0; fileNum < nbOpenFiles; ++fileNum) {
      fclose(openFiles[fileNum]);
    }
    execlp("less", "less", "-RS", NULL);
    // Si on arrive ici, c’est que less n’a pas pu être exécuté,
    // alors on affiche la sortie nous-mêmes
    int c;
    while ((c = getchar()) != EOF) {
      putchar(c);
    }
    exit(EXIT_SUCCESS);
  } else {
    dup2(pipeFd[1], STDOUT_FILENO);
    close(pipeFd[0]);
    close(pipeFd[1]);
  }
}
#define SetPrintToLess(...) _SetPrintToLess(ARRAY_SIZE((FILE * []){ __VA_ARGS__ }), (FILE * []){ __VA_ARGS__ })


cmd_string MakeCMD(int beg, int end)
/*
  Routine permettant de recomposer la ligne de commande, en
  particulier pour obtenir le nom du graphe généré (avec les
  options). On met dans une chaîne les arguments CLI.argv[i]
  pour i∈[beg;end[.

  Si un argument comprend au moins une espace, il est alors échappé
  avec des apostrophes de façon à être interprété comme un seul argument.
  Les arguments sont séparés par une espace. Le dernier argument est
  toujours suivi d'une espace, éventuellement inutile.
*/
{
  cmd_string cmd = { "" };
  int pos = 0;
  for (int argNum = beg; argNum < end; ++argNum) {
    if (strchr(CLI.argv[argNum], ' ') != NULL) {
      cstring argEnd = CLI.argv[argNum], prevArgEnd;
      pos += sprintf(cmd.s + pos, "'");
      while (prevArgEnd = argEnd, (argEnd = strchr(argEnd, '\'')) != NULL) {
        pos += sprintf(cmd.s + pos, "%.*s'\\''", (int)(argEnd - prevArgEnd), prevArgEnd);
        ++argEnd;
      }
      pos += sprintf(cmd.s + pos, "%s' ", prevArgEnd);
    } else {
      pos += sprintf(cmd.s + pos, "%s ", CLI.argv[argNum]);
    }
  }
  return cmd;
}


void Grep(void)
/*
  Cherche dans le manuel la section enregistrée dans CLI.argsStack,
  qui doit contenir au moins un élément.
*/
{
  cmd_string word;
  int wordLen = sprintf(word.s, "%s", CLI.argv[CLI.argsStack[0]]);
  for (int num = 1; num < CLI.argsStackLen; ++num) {
    wordLen += sprintf(word.s + wordLen, " %s", CLI.argv[CLI.argsStack[num]]);
  }
  FILE * manual = fopen(GetDataFilePath("MANUAL.txt").s, "rb");
  CheckError(manual == NULL, 35);
  int headingLevel = 2 + CLI.argsStackLen, prefixLen = heading_prefixes_len[headingLevel];
  long lastPos = 0, lastHeadingPos = -1;
  parser_buf line, buf;
  while (fgets(line, BUF_LEN, manual) != NULL) {
    if (has_prefix(line, heading_prefixes[headingLevel])) {
      if (lastHeadingPos < 0) {
        lastHeadingPos = lastPos;
      }
      replace_all(line + prefixLen, buf, &remove_delimiters);
      if (has_prefix(buf, word.s) && strchr(" \n", buf[wordLen]) != NULL) {
        break;
      }
    } else {
      lastHeadingPos = -1;
    }
    lastPos = ftell(manual);
  }
  if (lastHeadingPos < 0) {
    fclose(manual);
    CustomError("argument incorrect. Aide sur « %s » non trouvée.", word.s);
    exit(EXIT_FAILURE);
  }
  printf("\n");
  print_manual_section(manual, lastHeadingPos);
  printf("\n");
  fclose(manual);
}

cstring NextArg(cstring desc)
{
  ++CLI.curArgNum;
  if (CLI.curArgNum >= CLI.argc || streq(CLI.argv[CLI.curArgNum], "?")) {
    if (CLI.curArgNum >= CLI.argc) {
      CustomError("paramètre « %s » manquant. Voici l'aide correspondante.",
        desc == NULL || strempty(desc) ? "(à préciser)" : desc);
    } else {
      CustomError("le paramètre « %s » n'a pas de section à son nom.\n   Voici l'aide d'une section supérieure.", CLI.curArg);
    }
    Grep();
    exit(EXIT_FAILURE);
  }
  return CLI.curArg = CLI.argv[CLI.curArgNum];
}

void CheckHelp(int level)
/*
  level doit valoir 0 pour une option de premier niveau (-check),
  1 ou 2 pour un niveau supérieur (-check routing, -check routing cluster).
*/
{
  CLI.argsStack[level] = CLI.curArgNum;
  CLI.argsStackLen = level + 1;
  if (CLI.curArgNum + 1 < CLI.argc && streq(CLI.argv[CLI.curArgNum + 1], "?")) {
    Grep();
    exit(EXIT_SUCCESS);
  }
}


void Help(void)
/* Affiche l'aide complète. */
{
  FILE * manual = fopen(GetDataFilePath("MANUAL.txt").s, "rb"),
    * history = fopen(GetDataFilePath("CHANGELOG.txt").s, "rb");
  CheckError(manual == NULL || history == NULL, 35);
  SetPrintToLess(manual, history);
  print_full_manual(manual, history);
  fclose(manual);
  fclose(history);
  exit(EXIT_SUCCESS);
}

void HelpAPropos(void)
/* Affiche l'aide sur les sections contenant le texte du paramètre suivant. */
{
  NextArg("term");
  FILE * manual = fopen(GetDataFilePath("MANUAL.txt").s, "rb");
  CheckError(manual == NULL, 35);
  SetPrintToLess(manual);
  long lastPos = 0, lastHeadingPos[heading_levels_nb + 1];
  bool alreadyShown[heading_levels_nb + 1];
  lastHeadingPos[3] = -1;
  bool isInHeading = false;
  int nbFound = 0;
  parser_buf line;
  while (fgets(line, BUF_LEN, manual) != NULL) {
    int headingLevel = get_heading_level(line);
    if (headingLevel >= 3) {
      if (!isInHeading) {
        lastHeadingPos[headingLevel] = lastPos;
        alreadyShown[headingLevel] = false;
        lastHeadingPos[headingLevel + 1] = -1;
        isInHeading = true;
      }
    } else {
      if (headingLevel >= 1) {
        lastHeadingPos[3] = -1;
      }
      isInHeading = false;
    }
    parser_buf strippedText;
    replace_all(line, strippedText, &remove_delimiters);
    if (strstr(strippedText, CLI.curArg) != NULL && lastHeadingPos[3] >= 0) {
      for (headingLevel = 3; headingLevel < heading_levels_nb && lastHeadingPos[headingLevel + 1] >= 0; ++headingLevel) {
        if (!alreadyShown[headingLevel]) {
          printf("\n");
          print_manual_section(manual, lastHeadingPos[headingLevel], true);
          alreadyShown[headingLevel] = true;
        }
      }
      printf("\n");
      print_manual_section(manual, lastHeadingPos[headingLevel]);
      ++nbFound;
      lastHeadingPos[headingLevel] = -1;
    }
    lastPos = ftell(manual);
  }
  printf("\n");
  if (nbFound <= 0) {
    printf("   \33[31;1mAucune entrée contenant le terme « %s » trouvée.\33[0m\n\n", CLI.curArg);
  }
  fclose(manual);
  exit(EXIT_SUCCESS);
}


void ListGraphs(void)
/* gengraph -list */
{
  FILE * manual = fopen(GetDataFilePath("MANUAL.txt").s, "rb");
  CheckError(manual == NULL, 35);
  parser_buf line;
  long sectionStartPos = -1;
  int nbGraphs = 0;
  while (fgets(line, BUF_LEN, manual) != NULL) {
    int headingLevel = get_heading_level(line);
    if (headingLevel == 1 && nbGraphs == 0) {
      sectionStartPos = ftell(manual);
    } else if (headingLevel == 3 && none_of(line[heading_prefixes_len[3]], "-?[`")) {
      ++nbGraphs;
    }
  }
  if (nbGraphs == 0) {
    fclose(manual);
    CustomError("aucun graphe n'a été trouvé dans le manuel.\nVeuillez réinstaller l'application.");
    exit(EXIT_FAILURE);
  }
  SetPrintToLess(manual);
  printf("%d graphes disponibles.\n", nbGraphs);
  rewind(manual);
  while (fgets(line, BUF_LEN, manual) != NULL) {
    trim_linefeed(line);
    int headingLevel = get_heading_level(line);
    if (headingLevel == 2 && ftell(manual) >= sectionStartPos) {
      printf("\n\33[32;1m%s\33[0m\n", line + heading_prefixes_len[2]);
    } else if (headingLevel == 3 && none_of(line[heading_prefixes_len[3]], "-?[`")) {
      print_between_patterns(line + heading_prefixes_len[3],
        ("   \33[33;1m", "%*s", "\33[0m", "%*[^(\n]", "\33[2;3m", "(= ", "\33[33m", "%*[^ )\n]", "\33[0;2;3m", "%*[^\n]"),
        "\33[0m\n");
    }
  }
  fclose(manual);
  exit(EXIT_SUCCESS);
}


void Version(void)
/* gengraph -version */
{
  FILE * manual = fopen(GetDataFilePath("MANUAL.txt").s, "rb");
  CheckError(manual == NULL, 35);
  parser_buf line;
  cstring beforeVersionStr = " – v", beforeVersionPtr;
  if (fgets(line, BUF_LEN, manual) == NULL || (beforeVersionPtr = strstr(line, beforeVersionStr)) == NULL) {
    fclose(manual);
    CustomError("impossible de trouver le numéro de version dans le manuel.\nVeuillez réinstaller l'application.");
    exit(EXIT_FAILURE);
  }
  cstring versionPtr = beforeVersionPtr + strlen(beforeVersionStr),
    afterVersionPtr = strstr(versionPtr + 1, " – ");
  if (afterVersionPtr == NULL) {
    afterVersionPtr = versionPtr + strlen(versionPtr);
  } else {
    printf("%.*s\n", (int)(afterVersionPtr - versionPtr), versionPtr);
  }
  fclose(manual);
  exit(EXIT_SUCCESS);
}


void PipeDot(void)
/*
  Gère l'option "-format dot<type>".

  Rem: on pourrait utiliser popen() au lieu de réécrire la ligne de
  commande et de lancer system(). Utilise la commande: dot.
*/
{
  cstring type = CLI.curArg + 3; // type=<type>
  CLI.argv[CLI.curArgNum] = "dot";

  /*
    On réécrit la ligne de commande :
    1. en remplaçant "-format dot<type>" par "-format dot"
    2. puis en ajoutant à la fin : "| dot -T<type> -K <filter>"
  */

  cmd_string cmd = MakeCMD(0, CLI.argc);
  sprintf(cmd.s + strlen(cmd.s), " | dot -T %s -K %s", type, SETT.dotfilter);
  system(cmd.s);
  exit(EXIT_SUCCESS);
}


enum { CMD_VISU, CMD_VISUH, CMD_MAINCC };

void ExtendCmd(int manner)
{
  CheckError((manner == CMD_VISU || manner == CMD_VISUH) && SETT.format == F_no, 24);

  cmd_string cmdBeg = MakeCMD(0, CLI.curArgNum), cmdEnd = MakeCMD(CLI.curArgNum + 1, CLI.argc), fullCmd;
  switch (manner){
  case CMD_VISU:
    sprintf(fullCmd.s, "%s-format %sdot %s| dot -Tpdf -K %s -o %s",
      cmdBeg.s, SETT.format==F_userdot ? "user" : "", cmdEnd.s, SETT.dotfilter, GRAPH_PDF);
    break;
  case CMD_VISUH:
    sprintf(fullCmd.s, "%s-format html %s> %s", cmdBeg.s, cmdEnd.s, GRAPH_HTML);
    break;
  case CMD_MAINCC:
    sprintf(fullCmd.s, "%s-check maincc | %s load - -fast %s", cmdBeg.s, CLI.argv[0], cmdEnd.s);
    break;
  default:
    FatalError(2, CLI.curArg);
  }
  printf("%s\n", fullCmd.s);
  system(fullCmd.s);
  exit(EXIT_SUCCESS);
}

void Visu(void)
/*
  Gère l'option "-visu". Utilise la commande: dot.

  On réécrit la ligne de commande:
  1. en remplaçant "-visu" par "-format userdot" si le SETT.format
     est "userdot" et par "-format dot" sinon
  2. puis en ajoutant à la fin: "| dot -Tpdf -K <filter> -o g.pdf"

  Si le SETT.format est F_no (c'est le cas si l'on a fait "-check maincc"
  ou "loadc" par exemple), alors il y a un problème puisqu'il faut
  qu'un graphe soit généré.
*/
{
  ExtendCmd(CMD_VISU);
}

void Visuh(void)
/*
  Gère l'option "-visuh", de manière similaire à "-visu".

  On réécrit la ligne de commande:
  1. en remplaçant "-visu" par "-format html"
  2. puis en ajoutant à la fin: "> g.html"

  Si le SETT.format est F_no (c'est le cas si l'on a fait "-check maincc"
  ou "loadc" par exemple), alors il y a un problème puisqu'il faut
  qu'un graphe soit généré.
*/
{
  ExtendCmd(CMD_VISUH);
}

void MainCC(void)
/*
  Gère l'option "-maincc".

  On réécrit la ligne de commande en remplaçant "-maincc" par "-check
  maincc | ./gengraph load - -fast". Utilise la commande: gengraph.
*/
{
  ExtendCmd(CMD_MAINCC);
}


#define CHRONOMAX 5 // nombre maximum de chronomètres

string TopChrono(int i)
/*
  Met à jour le chronomètre interne numéro i (i=0..CHRONOMAX-1) et
  renvoie sous forme de string (=char*) le temps écoulé depuis le
  dernier appel à la fonction pour le même chronomètre. La précision
  dépend du temps mesuré. Elle varie entre la minute et le 1/1000e de
  seconde. Plus précisément le format est le suivant:

  1d00h00'  si le temps est > 24h (précision: 1')
  1h00'00"  si le temps est > 60' (précision: 1s)
  1'00"0    si le temps est > 1'  (précision: 1/10s)
  1"00      si le temps est > 1"  (précision: 1/100s)
  0"000     si le temps est < 1"  (précision: 1/1000s)

  Pour initialiser et mettre à jour tous les chronomètres (dont le
  nombre vaut CHRONOMAX), il suffit d'appeler une fois la fonction,
  par exemple avec TopChrono(0). Si i<0, alors les pointeurs alloués
  par l'initialisation sont désalloués. La durée maximale est limitée
  à 100 jours. Si une erreur se produit (durée supérieure ou erreur
  dans l'obtention du temps), alors on renvoie la chaîne "--error--".

  Exemple d'usage:

    TopChrono(0); // initialise le chrono numéro 0
    x=f(y);       // appel à une fonction
    printf("time=%s\n",TopChrono(0)); // affiche le temps écoulé
    TopChrono(-1); // libère les pointeurs alloués

  clock() est limité à 72 minutes sur les systèmes 32 bits. Pour des durées
  en microsecondes mais plus beaucoup plus longues, il faut utiliser
  gettimeofday() comme ceci:

  gettimeofday(&t0,NULL);
  ...
  gettimeofday(&t1,NULL);
  int64_t t = (int64_t)(t1.tv_sec-t0.tv_sec)*1000000 + t1.tv_usec-t0.tv_usec;
*/
{
  CheckError(i>=CHRONOMAX,26);

  /* variables globales, locale à la fonction */
  static int first=1; /* =1 ssi c'est la 1ère fois qu'on exécute la fonction */
  static string str[CHRONOMAX];
  static struct timeval last[CHRONOMAX];
  struct timeval tv;
  int j;

  if(i<0){ /* libère les pointeurs */
    if(!first) /* on a déjà alloué les chronomètres */
      for(j=0;j<CHRONOMAX;j++)
        free(str[j]);
    first=1;
    return NULL;
  }

  /* tv=temps courant */
  int err=gettimeofday(&tv,NULL);

  if(first){ /* première fois, on alloue puis on renvoie TopChrono(i) */
    first=0;
    for(j=0;j<CHRONOMAX;j++){
      str[j]=malloc(10); // assez grand pour "--error--", "99d99h99'" ou "23h59'59""
      last[j]=tv;
    }
  }

  /* t=temps en 1/1000" écoulé depuis le dernier appel à TopChrono(i) */
  int64_t t=(int64_t)(tv.tv_sec-last[i].tv_sec)*1000 + (tv.tv_usec-last[i].tv_usec)/1000;
  last[i]=tv; /* met à jour le chrono interne i */
  if((t<0)||(err)) t=LONG_MAX; /* temps erroné */

  /* écrit le résultat dans str[i] */
  for(;;){ /* pour faire un break */
    /* ici t est en millième de seconde */
    if(t<1000){ /* t<1" */
      sprintf(str[i],"0\"%03"PRId64,t);
      break;
    }
    t /= 10; /* t en centième de seconde */
    if(t<6000){ /* t<60" */
      sprintf(str[i],"%"PRId64"\"%02"PRId64,t/100,t%100);
      break;
    }
    t /= 10; /* t en dixième de seconde */
    if(t<36000){ /* t<1h */
      sprintf(str[i],"%"PRId64"'%02"PRId64"\"%"PRId64,t/360,(t/10)%60,t%10);
      break;
    }
    t /= 10; /* t en seconde */
    if(t<86400){ /* t<24h */
      sprintf(str[i],"%"PRId64"h%02"PRId64"'%02"PRId64"\"",t/3600,(t/60)%60,t%60);
      break;
    }
    t /= 60; /* t en minute */
    if(t<144000){ /* t<100 jours */
      sprintf(str[i],"%"PRId64"d%02"PRId64"h%02"PRId64"'",t/1440,(t/60)%24L,t%60);
      break;
    }
    /* error ... */
    sprintf(str[i],"--error--");
  }

  return str[i];
}


extern inline void ruling(cstring s, int n);


string millier(long i)
/*
  Renvoie une chaîne de caractères correspondant à l'entier long i
  écrit avec le séparateur des milliers ','. Ne pas faire de free()
  sur le pointeur renvoyé.

  Ex: > printf("n=%s\n",millier(-123456789));
      > n=-123,456,789
*/
{
  static char r[64];
  string p,s=r; /* r=résultat final, s=r ou r+1 si i<0 */
  int n;

  snprintf(r,ARRAY_SIZE(r),"%li",i); /* écrit i dans r */
  if(i<0) s++; /* si i<0, r="-123..." */
  n=strlen(s); /* n=longueur(r) sans le signe */
  p=s+n-3;
  n=4; /* 3 derniers chiffres et caractère nul de fin */

  while(p>s){
    memmove(p+1,p,n*sizeof(*p));
    *p=',';
    n+=4; /* 3 chiffres et le séparateur */
    p-=3; /* paquet de 3 chiffres */
  }

  return r;
}
