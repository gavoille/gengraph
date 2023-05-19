#include "cli.h"
#include "manual_parsing.h"
#include "settings.h"


double VSIZESTD=0.05, VSIZEXY=0.12, LEN=1.0;

cli_data CLI;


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


void Erreur(int erreur) /* affiche l'erreur et termine avec exit() */
{
  static string const messages[] = {
      NULL,
    // 1
      "paramètre de -xy non reconnu.",
      "option non reconnue.",
      "espace mémoire insuffisant.",
      "nombre de paramètres trop grand.",
      "format de sortie inconnu.",
      "paramètre incorrect.",
      "ouverture du fichier impossible.",
      "tableau de coordonnées inexistant.",
      "paramètre de -vcolor non reconnu.",
      "nom de graphe absent ou inconnu, ou erreur dans les paramètres.",
    // 11
      "le graphe doit être connexe.",
      "paramètre de -check non reconnu.",
      "format de famille de graphes invalide.",
      "paramètre de -filter non reconnu.",
      "graphe(s) non trouvé(s).",
      "plage de valeurs incorrecte.",
      "nom ou identifiant de sommets trop grand.",
      "il faut C⁻¹ injective, soit aᵢ·i + bᵢ ≡ 0 (mod k) pour tous les i.",
      "nom de fichier trop long.",
      "nombre de couleurs dans la palette trop important.",
    // 21
      "code inconnu dans la fonction SortInt().",
      "sommet de valeur négative dans le format standard.",
      "code inconnu dans la fonction routing_test().",
      "option -visu incompatible avec -format no.",
      "la variante -fast n'est pas implémentée pour ce graphe.",
      "numéro de chronomètre incorrect.",
      "plusieurs options -check sur la ligne de commande.",
      "mauvais format du fichier d'entrée.",
      "loadc et -not/-permute sont incompatibles.",
      "loadc devrait être suivi d'une option -check.",
    // 31
      "le graphe doit être simple et non orienté, essayez -check info.",
      "problème dans la génération du graphe.",
      "dépassement arithmétique.",
      "la séquence de degrés n'est pas graphique.",
      "-caption ne devrait contenir qu'une occurence du format %XXX.",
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
      "l'entier doit être inférieur à INT_MAX.",
      "algorithme non implémenté.",
      "graphe vide ou dfs()/bfs() à partir d'un sommet non valide.",
      "paramètre de -dot non reconnu.",
      "la variante qui s'applique (option -variant v) n'est pas valide.",
    // 51
      "plusieurs options -dot attr sur la ligne de commande.",
      "plusieurs options -variant sur la ligne de commande.",
      "impossible d'ouvrir le manuel, veuillez réinstaller l'application.",
  };
  string s = 1 <= erreur && erreur < ARRAY_SIZE(messages) ? // normalement toujours vrai
    messages[erreur] : "code d'erreur inconnu.";
  fprintf(stderr, "Erreur : %s\n", s);
  exit(EXIT_FAILURE);
}


cstring GetDataFilePath(cstring filename)
{
  static cmd_string file_path;
  extern cstring DATAPATH;
  sprintf(file_path, "%s/%s", DATAPATH, filename);
  return file_path;
}


void name_vector(string S, const int* R, int n, cstring sep, cstring par, int d, cstring f)
/*
  Écrit dans S le nom représenté par les n premiers entiers (chiffres)
  du tableau R. Les chiffres sont séparées par la chaîne "sep" (qui
  peut être vide pour signifier qu'il n'y a pas de séparation). Le mot
  est parenthésé par la chaîne "par" qui peut soit être vide soit
  avoir deux caractères: par[0]=parenthèse gauche (ouvrante),
  par[1]=parenthèse droite (fermante). Si d>0, les chiffres de R sont
  écrits dans le sens croissant des indices (vers la droite), sinon
  c'est dans le sens des indices décroissant (sens normal des
  nombres). La chaîne f indique le format d'affichage (avec printf) de
  l'entier R[i]. En général, il s'agit de "%i".

  Ex: R={3,6,1}, n=3, f="%i".
   si d=1, sep="," et par="{}" alors S="{3,6,1}"
   si d=1, sep="-" et par=""   alors S="3-6-1"
   si d=1, sep=""  et par=""   alors S="361"
   si d=0, sep=""  et par=""   alors S="163"
*/
{
  int i,b,c;
  int p=!ESTVIDE(par); /* p=0 ou 1=nombre de caractères écrits dans S */

  if(d>0) c=1,i=0,b=n;
  else c=-1,i=n-1,b=-1;

  /* parcourt R dans un sens ou l'autre */
  VIDE(S); /* vide la chaîne S */
  while(i!=b){
    p+=sprintf(S+p,f,R[i]);
    if(p>NAMEMAX) Erreur(17);
    i += c;
    if(i!=b) p+=sprintf(S+p,"%s",sep);
  }

  /* met les parenthèses ? */
  if(!ESTVIDE(par)){
    S[0]=par[0];
    S[p]=par[1];
    S[p+1]='\0';
  }
}

void name_base(string S, int u, int b, int n, cstring sep, cstring par, int d)
/*
  Comme name_vector(...,n,sep,par,d,"%i") sauf que S est l'écriture de
  l'entier u écrit en base b. Si n<=0, alors on calcule n comme étant
  le nombre chiffres pour écrire u en base b. Autrement dit, u sera
  écrit dans ce cas sur un nombre variable de chiffres.

  Ex: u=361, b=10 et d=0.
   si n=3, sep="," et par="{}" alors S="{3,6,1}"
   si n=4, sep="-" et par=""   alors S="0-3-6-1"
   si n=4, sep=""  et par=""   alors S="0361"
   si n=0, sep=""  et par=""   alors S="361"
*/
{
  if(b<2) return;
  int R[NAMEMAX],i=0;
  do R[i++]=u%b, u/=b; while(u>0); // écrit au moins un chiffre
  if(n<=0) n=i; // n=i=nombre chiffres écrits dans R
  else for(;i<n;i++) R[i]=0; // sinon remplit le reste avec des 0
  name_vector(S,R,n,sep,par,d,"%i");
}


string MakeCMD(string s, int deb, int fin)
/*
  Routine permettant de recomposer la ligne de commande, en
  particulier pour obtenir le nom du graphe généré (avec les
  options). On ajoute à la fin de la chaîne s les arguments CLI.argv[i]
  pour i∈[deb,fin[. Si s=NULL alors un pointeur statique sur la chaîne
  est renvoyée, pointeur qui n'a donc pas besoin d'être libéré.

  Si un argument comprend un espace, il est alors parenthésé par '...'
  de façon à être interprété comme un seul argument. Les arguments
  sont séparés par un espace. Le dernier argument est toujours suivi
  d'un espace, éventuellement inutile.
*/
{
  static cmd_string r;
  if(s==NULL) { s=r; VIDE(s); }
  int pos = strlen(s);

  for(int i=deb;i<fin;i++)
    // ajout de guillemets simples si l'argument est en plusieurs mots
    pos += sprintf(s + pos, strchr(CLI.argv[i],' ') ? "'%s' " : "%s ", CLI.argv[i]);

  return s;
}


/***************************************
        LANCEMENTS DE COMMANDES
***************************************/

void Grep(int i)
/*
  Cherche le mot CLI.argv[i] dans l'aide contenu dans le manuel du
  programme, puis termine par exit().

  Plusieurs cas peuvent se présenter:

  Cas 0: si un CLI.argv[j]="-", pour j=0..i, on le saute car cela ne peut
   être ni une option ni un graphe dont on peut trouver l'aide.

  Cas 1: CLI.argv[i] est une option, ou aucun CLI.argv[j] avec j<i n'est pas
   une option.  Alors on affiche l'aide allant de "^....CLI.argv[i]($| )"
   à "^$".

  Cas 2: CLI.argv[j] est une option mais pas CLI.argv[i] avec j<i. Dans ce
   cas, on pose mot=CLI.argv[j]" "CLI.argv[j+1]" "..." "CLI.argv[i]. Alors on
   affiche l'aide allant de "[ ]{7}mot($| )" à "^$" ou "^[ ]{7}-fin"
   avec fin défini de sorte que mot ne soit pas un préfixe.

  En fait on bride la recherche de l'option à CLI.argv[i-1] ou CLI.argv[i-2]
  seulement, si bien que j=i, i-1 ou i-2.
*/
{
  int j,t;

  // enlève les arguments "-" de la liste des arguments

  for(t=j=0;t<=i;t++)
    if(strcmp(CLI.argv[j],"-")) j++;
    else CLI.argv[j]=CLI.argv[t],i--;
  j=i;

  DEBUG(
        for(t=0;t<=i;t++) printf("%s ",CLI.argv[t]);
        printf("\n");
        fflush(stdout);
        );

  do{ // calcule j=i, i-1 ou i-2
    if((i>0)&&(*CLI.argv[i-0]=='-')){ j=i-0; break; }
    if((i>1)&&(*CLI.argv[i-1]=='-')){ j=i-1; break; }
    if((i>2)&&(*CLI.argv[i-2]=='-')){ j=i-2; break; }
  }while(0);

  // construit le mot

  cmd_string word = "";
  for(t=j;t<=i;t++){
    strcat(word,CLI.argv[t]);
    if(t<i) strcat(word," ");
  }

  // trouve la section dans le fichier et l'affiche

  cstring prefixes[] = { "....", "....   " };
  int headingLevel = j != i ? 4 : 3;
  cstring prefix = prefixes[headingLevel - 3];
  int prefixLen = strlen(prefix), wordLen = strlen(word);

  FILE * manual = fopen(GetDataFilePath("MANUAL.txt"), "rb");
  if (manual == NULL) {
    Erreur(53);
  }
  long lastPos = 0, lastHeadingPos = -1;
  cmd_string line;
  while (fgets(line, CMDMAX, manual) != NULL) {
    if (strncmp(line, prefix, prefixLen) == 0) {
      if (lastHeadingPos < 0) {
        lastHeadingPos = lastPos;
      }
      char const * lineRd = line + prefixLen;
      for (char * lineWr = line + prefixLen; *(lineWr - 1) != '\0'; ++lineWr) {
        if (strncmp(lineRd, "``", 2) == 0) {
          lineRd += 2;
        }
        *lineWr = *lineRd;
        ++lineRd;
      }
      if (strncmp(line + prefixLen, word, wordLen) == 0 && strchr(" \n", line[prefixLen + wordLen]) != NULL) {
        break;
      }
    } else {
      lastHeadingPos = -1;
    }
    lastPos = ftell(manual);
  }
  if (lastHeadingPos >= 0) {
    fseek(manual, lastHeadingPos, SEEK_SET);
    printf("\n");
    while (fgets(line, CMDMAX, manual) != NULL && strncmp(line, prefix, prefixLen) == 0) {
      printf("%*s%s", prefixLen, "", line + prefixLen);
    }
    do {
      printf("%s", line);
    } while (fgets(line, CMDMAX, manual) != NULL && (strcmp(line, "\n") == 0 || strspn(line, " .") > prefixLen));
  } else {
    printf("Erreur : argument incorrect.\nAide sur « %s » non trouvée.\n", word);
  }
  fclose(manual);

  exit(EXIT_SUCCESS);
}


cstring GetArgInc(int *i)
/*
  Retourne CLI.argv[i], s'il existe, puis incrémente i. Si l'argument
  n'existe pas ou si CLI.argv[i]="?", on affiche l'aide en ligne sur le
  dernier argument demandé et l'on s'arrête.
*/
{
  if(((*i)==CLI.argc)||(strcmp(CLI.argv[*i],"?")==0)) Grep((*i)-1);
  return CLI.argv[(*i)++];
}


void NextArg(int *i)
/*
  Vérifie si le prochain argument existe et incrémente i. S'il
  n'existe pas ou si c'est "?", une aide sur le dernier argument est
  affichée comme l'aurait fait GetArgInc(). Cette fonction devrait
  être appelée chaque fois que le prochain argument doit être testé
  avec: if EQUAL("..."). Si on ne le fait pas, alors c'est un
  "Segmentation fault".
*/
{
  (*i)++;
  GetArgInc(i);
  (*i)--;
}

void CheckHelp(int *i)
/*
  Incrémente i puis vérifie si l'argument est "?". Si tel est le cas,
  une aide est affichée sur CLI.argv[i] (avant incrémentation).  Cette
  fonction devrait être typiquement appellée lorsqu'on vérifie l'aide
  pour un graphe sans paramètre. Sinon c'est fait par GetArgInc().
*/
{
  (*i)++;
  if((*i!=CLI.argc)&&(strcmp(CLI.argv[*i],"?")==0)) Grep((*i)-1);
}


void Help(int i)
/*
  Affiche:
  - l'aide complète si CLI.argv[i] est "-help" ou "?", ou
  - les paragraphes contenant CLI.argv[i].
  Puis sort par exit().

  Utilise les commandes: sed, less, awk, sort.
*/
{
  cmd_string s;
  int pos = sprintf(s, "< %s ", GetDataFilePath("MANUAL.txt"));
  i++;
  if((i==CLI.argc)||(CLI.argv[i][0]=='?'))
    strcpy(s + pos, "sed -e 's/^[.][.][.][.][.]*/    /g' | less"); /* aide complète */
  else{
    sprintf(s + pos, "awk 'BEGIN{x=\".....\"}/^[.]{4}./{x=$0} /%s/{if(x!=\".....\")print substr(x,5)}' | sort -u", CLI.argv[i]);
  }
  system(s);
  exit(EXIT_SUCCESS);
}


void ListGraphs(void)
/*
  gengraph -list
*/
{
  FILE * manual = fopen(GetDataFilePath("MANUAL.txt"), "rb");
  if (manual == NULL) {
    Erreur(53);
  }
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
    printf("Erreur : aucun graphe n'a été trouvé dans le manuel.\nVeuillez réinstaller l'application.\n");
  } else {
    int pipeFd[2];
    pipe(pipeFd);
    if (fork() == 0) {
      dup2(pipeFd[1], STDOUT_FILENO);
      close(pipeFd[0]);
      close(pipeFd[1]);
      printf("%d graphes trouvés.\n", nbGraphs);
      rewind(manual);
      while (fgets(line, BUF_LEN, manual) != NULL) {
        trim_linefeed(line);
        int headingLevel = get_heading_level(line);
        if (headingLevel == 2 && ftell(manual) >= sectionStartPos) {
          printf("\n\33[32;1m%s\33[0m\n", line + heading_prefixes_len[2]);
        } else if (headingLevel == 3 && none_of(line[heading_prefixes_len[3]], "-?[`")) {
          cstring headingStart = line + heading_prefixes_len[3], equivStart = strstr(headingStart, "(=");
          int firstWordEnd;
          sscanf(headingStart, "%*s%n", &firstWordEnd);
          int beforeEquivLen = equivStart == NULL ? strlen(headingStart) : equivStart - headingStart;
          if (equivStart == NULL) {
            equivStart = headingStart + strlen(headingStart);
          }
          printf("  \33[33;1m%.*s\33[0m%.*s", firstWordEnd, headingStart,
            beforeEquivLen - firstWordEnd, headingStart + firstWordEnd);
          if (equivStart != NULL) {
            int equivFirstWordStart, equivFirstWordEnd;
            sscanf(equivStart, "(= %n%*s%n", &equivFirstWordStart, &equivFirstWordEnd);
            printf("\33[2m%.*s\33[33m%.*s\33[0;2m%s\33[0m\n", equivFirstWordStart, equivStart,
              equivFirstWordEnd - equivFirstWordStart, equivStart + equivFirstWordStart, equivStart + equivFirstWordEnd);
          }
        }
      }
      fclose(manual);
    } else {
      dup2(pipeFd[0], STDIN_FILENO);
      close(pipeFd[0]);
      close(pipeFd[1]);
      fclose(manual);
      execlp("less", "less", "-R", NULL);
    }
  }
  exit(EXIT_SUCCESS);
}


void Version(void)
/*
  gengraph -version
*/
{
  FILE * manual = fopen(GetDataFilePath("MANUAL.txt"), "rb");
  if (manual == NULL) {
    Erreur(53);
  }
  cmd_string line;
  if (fgets(line, CMDMAX, manual) != NULL) {
    cstring beforeVersionStr = " – v",
      beforeVersionPtr = strstr(line, beforeVersionStr);
    if (beforeVersionPtr == NULL) {
      printf("Erreur : impossible de trouver le numéro de version dans le manuel.\nVeuillez réinstaller l'application.\n");
    } else {
      cstring versionPtr = beforeVersionPtr + strlen(beforeVersionStr),
        afterVersionPtr = strstr(versionPtr + 1, " – ");
      if (afterVersionPtr == NULL) {
        afterVersionPtr = versionPtr + strlen(versionPtr);
      } else {
        printf("%.*s\n", (int)(afterVersionPtr - versionPtr), versionPtr);
      }
    }
  }
  fclose(manual);
  exit(EXIT_SUCCESS);
}


void PipeDot(int j)
/*
  Gère l'option "-format dot<type>".

  Rem: on pourrait utiliser popen() au lieu de réécrire la ligne de
  commande et de lancer system(). Utilise la commande: dot.
*/
{
  CheckHelp(&j);j--; /* vérifie l'aide, ici CLI.argv[j]="dot<type>" */
  cstring type=CLI.argv[j]+3; /* type=<type> */
  CLI.argv[j] = "dot";

  /*
    On réécrit la ligne de commande :
    1. en remplaçant "-format dot<type>" par "-format dot"
    2. puis en ajoutant à la fin : "| dot -T<type> -K <filter>"
  */

  string s = MakeCMD(NULL, 0, CLI.argc); // ne pas libérer ce pointeur
  sprintf(s + strlen(s), " | dot -T %s -K %s", type, SETT.DOTFILTER);
  system(s);
  exit(EXIT_SUCCESS);
}


enum { CMD_VISU, CMD_VISUH, CMD_MAINCC };

void ExtendCmd(int manner, int j)
{
  CheckHelp(&j); j--; /* vérifie l'aide, CLI.argv[j]="-visu", "-visuh" ou "-maincc" */
  if((manner == CMD_VISU || manner == CMD_VISUH) && SETT.FORMAT==F_no) Erreur(24);

  cmd_string cmd_beg, cmd_end, full_cmd = "echo '?!ExtendCmd!?'";
  MakeCMD(cmd_beg, 0, j);
  MakeCMD(cmd_end, j+1, CLI.argc);
  switch (manner){
  case CMD_VISU:
    sprintf(full_cmd, "%s -format %sdot %s | dot -Tpdf -K %s -o %s",
      cmd_beg, SETT.FORMAT==F_userdot ? "user" : "", cmd_end, SETT.DOTFILTER, GRAPH_PDF);
    break;
  case CMD_VISUH:
    sprintf(full_cmd, "%s -format html %s > %s", cmd_beg, cmd_end, GRAPH_HTML);
    break;
  case CMD_MAINCC:
    sprintf(full_cmd, "%s -check maincc | %s load - -fast %s", cmd_beg, CLI.argv[0], cmd_end);
    break;
  }
  system(full_cmd);
  exit(EXIT_SUCCESS);
}

void Visu(int j)
/*
  Gère l'option "-visu". Utilise la commande: dot.

  On réécrit la ligne de commande:
  1. en remplaçant "-visu" par "-format userdot" si le SETT.FORMAT
     est "userdot" et par "-format dot" sinon
  2. puis en ajoutant à la fin: "| dot -Tpdf -K <filter> -o g.pdf"

  Si le SETT.FORMAT est F_no (c'est le cas si l'on a fait "-check maincc"
  ou "loadc" par exemple), alors il y a un problème puisqu'il faut
  qu'un graphe soit généré.
*/
{
  ExtendCmd(CMD_VISU, j);
}

void Visuh(int j)
/*
  Gère l'option "-visuh", de manière similaire à "-visu".

  On réécrit la ligne de commande:
  1. en remplaçant "-visu" par "-format html"
  2. puis en ajoutant à la fin: "> g.html"

  Si le SETT.FORMAT est F_no (c'est le cas si l'on a fait "-check maincc"
  ou "loadc" par exemple), alors il y a un problème puisqu'il faut
  qu'un graphe soit généré.
*/
{
  ExtendCmd(CMD_VISUH, j);
}

void MainCC(int j)
/*
  Gère l'option "-maincc".

  On réécrit la ligne de commande en remplaçant "-maincc" par "-check
  maincc | ./gengraph load - -fast". Utilise la commande: gengraph.
*/
{
  ExtendCmd(CMD_MAINCC, j);
}

/***************************************
    Fin des lancements de commandes
***************************************/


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
  if(i>=CHRONOMAX) Erreur(26);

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
      sprintf(str[i],"0\"%03li",t);
      break;
    }
    t /= 10; /* t en centième de seconde */
    if(t<6000){ /* t<60" */
      sprintf(str[i],"%li\"%02li",t/100,t%100);
      break;
    }
    t /= 10; /* t en dixième de seconde */
    if(t<36000){ /* t<1h */
      sprintf(str[i],"%li'%02li\"%li",t/360,(t/10)%60,t%10);
      break;
    }
    t /= 10; /* t en seconde */
    if(t<86400){ /* t<24h */
      sprintf(str[i],"%lih%02li'%02li\"",t/3600,(t/60)%60,t%60);
      break;
    }
    t /= 60; /* t en minute */
    if(t<144000){ /* t<100 jours */
      sprintf(str[i],"%lid%02lih%02li'",t/1440,(t/60)%24L,t%60);
      break;
    }
    /* error ... */
    sprintf(str[i],"--error--");
  }

  return str[i];
}


void ruling(cstring s, int n)
{
  for(int i=0;i<n;i++) printf("%s",s);
}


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
