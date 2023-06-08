#include "cli.h"
#include "settings.h"
#include "graph_output.h"

#include <sys/time.h>


#define GRAPH_PDF  "g.pdf"  // nom du graphe de sortie par défaut
#define GRAPH_HTML "g.html" // nom du graphe de sortie HTML par défaut


cli_data CLI = {};


/*
  Pour le formatage
  -----------------
  En C, \e ne marche pas, il faut utiliser \33.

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
        echo -ne '\\e['$i'm -> \e['$i'mHello, World!\e[0m\t\t'
        echo -ne '\\e[33;40;'$i'm -> \e[33;40;'$i'mHello, World!\e[0m\n'
      done
      for i in `seq 0 7`; do
        echo -ne '\\e[3'$i'm -> \e[3'$i'mHello, World!\e[0m\t\t'
        echo -ne '\\e[4'$i'm -> \e[4'$i'mHello, World!\e[0m\n'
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
      "cette version de l'application ne prend pas en charge l'empilement de plus de %d requêtes\n"
      "   (dépassement avec le paramètre n° %d « %s »).",
      "format de sortie inconnu.",
      "paramètre incorrect.",
      "ouverture du fichier « %s » impossible.",
      "tableau de coordonnées inexistant.",
      "paramètre de -vcolor non reconnu.",
      "impossible d'ouvrir le navigateur, veuillez indiquer la commande dans la variable d'environnement URL_OPENER.",
    // 11
      "le graphe doit être connexe.",
      "paramètre de -check non reconnu.",
      "format de famille de graphes invalide.",
      "paramètre de -filter non reconnu.",
      "graphe(s) non trouvé(s).",
      "plage de valeurs incorrecte.",
      "nom ou identifiant de sommet trop grand.",
      "le mot « %s » ne correspond à aucun nom de graphe.",
      "l'option « %s » n'existe pas ou requiert un graphe précédent.",
      "nombre de couleurs dans la palette trop important.",
    // 21
      "code inconnu dans la fonction SortInt().",
      "sommet de valeur négative dans le format standard.",
      "code inconnu dans la fonction routing_test().",
      "option -visu incompatible avec -format no.",
      "la variante -fast n'est pas implémentée pour ce graphe.",
      "impossible de démarrer un autre programme (nécessaire pour « %s »).",
      "impossible de lancer le programme « %s » (introuvable, accès non autorisé…).",
      "mauvais format du fichier d'entrée.",
      "loadc est incompatible avec -not et avec -permute.",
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


void PipeDot(void)
/*
  Gère l'option "-format dot<type>". Utilise la commande : dot.
*/
{
  cstring type = CLI.curArg + 3; // type=<type>

  int pipeFd[2];
  pipe(pipeFd);
  pid_t childPid = fork();
  if (childPid < 0) {
    FatalError(26, "dot");
  } else if (childPid > 0) {
    // processus père, qui a la main sur le terminal
    dup2(pipeFd[0], STDIN_FILENO);
    close(pipeFd[0]);
    close(pipeFd[1]);
    execlp("dot", "dot", "-T", type, "-K", VIEW.dot.filter, NULL);
    execl("dot", "dot", "-T", type, "-K", VIEW.dot.filter, NULL);
    // si on arrive ici, c'est que dot n'a pas pu être exécuté
    FatalError(27, "dot");
  } else {
    // processus fils
    dup2(pipeFd[1], STDOUT_FILENO);
    close(pipeFd[0]);
    close(pipeFd[1]);
  }
}


enum { CMD_VISU, CMD_VISUH, CMD_MAINCC };

void ExtendCmd(int manner)
{
  CheckError((manner == CMD_VISU || manner == CMD_VISUH) && SETT.format == F_no, 24);

  cmd_string cmdBeg = MakeCMD(0, CLI.curArgNum), cmdEnd = MakeCMD(CLI.curArgNum + 1, CLI.argc), fullCmd;
  switch (manner){
  case CMD_VISU:
    sprintf(fullCmd.s, "%s-format %sdot %s| dot -Tpdf -K %s -o %s",
      cmdBeg.s, SETT.format==F_userdot ? "user" : "", cmdEnd.s, VIEW.dot.filter, GRAPH_PDF);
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
