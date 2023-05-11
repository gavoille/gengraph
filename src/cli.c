#include "cli.h"
#include "settings.h"


double VSIZESTD=0.05, VSIZEXY=0.12, LEN=1.0;

int ARGC;
cstring *ARGV;


void Erreur(int const erreur) /* affiche l'erreur et termine avec exit() */
{
  static string const messages[] = {
    NULL,
    "option -xy non reconnue.",
    "option non reconnue.",
    "espace mémoire insuffisant.",
    "nombre trop grand de paramètres.",
    "format de sortie inconnu.",
    "paramètre incorrect.",
    "ouverture du fichier impossible.",
    "tableau de coordonnées inexistant.",
    "option -vcolor non reconnue.",
    "nom de graphe absent, inconnu ou erreur dans les paramètres.",
    "le graphe doit être connexe.",
    "option -check non reconnue.",
    "format de famille de graphes invalide.",
    "option -filter non reconnue.",
    "graphe(s) non trouvé(s).",
    "plage de valeurs incorrecte.",
    "nom ou identifiant de sommets trop grand.",
    "il faut C⁻¹ injective, soit aᵢ·i + bᵢ ≡ 0 (mod k) pour tous les i.",
    "nom de fichier trop long.",
    "nombre de couleurs dans la palette trop important.",
    "code inconnue dans la fonction SortInt().",
    "sommet de valeur négative dans le format standard.",
    "code inconnu dans la fonction routing_test().",
    "option -visu incompatible avec -format no.",
    "la variante -fast n'est pas implémentée pour ce graphe.",
    "numéro de chronomètre incorrect.",
    "plusieurs options -check sur la ligne de commande.",
    "mauvais format du fichier d'entrée.",
    "loadc et -not/-permute sont incompatibles.",
    "loadc devrait être suivi d'une option -check.",
    "le graphe doit être simple et non-orienté, essayez -check info.",
    "problème dans la génération du graphe.",
    "dépassement arithmétique.",
    "la séquence de degré n'est pas graphique.",
    "-caption ne devrait contenir qu'une occurence du format %XXX.",
    "le graphe doit comporter au moins une arête.",
    "sommet n'appartenant pas au graphe.",
    "la probabilité devrait être dans l'intervalle [0,1].",
    "schéma de routage non reconnu.",
    "fonction de hachage non reconnue.",
    "scenario non reconnu.",
    "nombre de coté du polygone incorrect.",
    "option -norm non reconnue.",
    "option définie seulement pour les graphes géométriques.",
    "signature incorrecte dans l'option -xy surface.",
    "l'entier doit être inférieur à INT_MAX.",
    "algorithme non implémenté.",
    "graphe vide ou dfs()/bfs() à partir d'un sommet non valide.",
    "option -dot non reconnue.",
    "la variante qui s'applique (option -variant v) n'est pas valide.",
    "plusieurs options -dot attr sur la ligne de commande.",
    "plusieurs options -variant sur la ligne de commande.",

  };
  string s = 1 <= erreur && erreur < ARRAY_SIZE(messages) ? // normalement toujours vrai
    messages[erreur] : "code d'erreur inconnu.";
  fprintf(stderr, "Erreur %d : %s\n", erreur, s);
  exit(EXIT_FAILURE);
}


void name_vector(string const S,
                 const int* const R, int const n,
                 cstring sep, cstring par, int const d,
                 cstring f)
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

void name_base(string const S,
               int u, int const b, int n,
               cstring sep, cstring par, int const d)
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


string MakeCMD(string s, int const deb, int const fin)
/*
  Routine permettant de recomposer la ligne de commande, en
  particulier pour obtenir le nom du graphe généré (avec les
  options). On ajoute à la fin de la chaîne s les arguments ARGV[i]
  pour i∈[deb,fin[. Si s=NULL alors un pointeur statique sur la chaîne
  est renvoyée, pointeur qui n'a donc pas besoin d'être libéré.

  Si un argument comprend un espace, il est alors parenthésé par '...'
  de façon à être interprété comme un seul argument. Les arguments
  sont séparés par un espace. Le dernier argument est toujours suivi
  d'un espace, éventuellement inutile.
*/
{
  static char r[CMDMAX];
  if(s==NULL) { s=r; VIDE(s); }
  int pos = strlen(s);

  for(int i=deb;i<fin;i++)
    // ajout de guillemets simples si l'argument est en plusieurs mots
    pos += sprintf(s + pos, strchr(ARGV[i],' ') ? "'%s' " : "%s ", ARGV[i]);

  return s;
}


/***************************************

        LANCEMENTS DE COMMANDES

***************************************/

void Grep(int i)
/*
  Cherche le mot ARGV[i] dans l'aide contenu dans le source du
  programme, puis termine par exit(). Utilise les commandes: sed,
  tail, awk.

  Plusieurs cas peuvent se présenter:

  Cas 0: si un ARGV[j]="-", pour j=0..i, on le saute car cela ne peut
   être ni une option ni un graphe dont on peut trouver l'aide.

  Cas 1: ARGV[i] est une option, ou aucun ARGV[j] avec j<i n'est pas
   une option.  Alors on affiche l'aide allant de "^....ARGV[i]($| )"
   à "^$".

  Cas 2: ARGV[j] est une option mais pas ARGV[i] avec j<i. Dans ce
   cas, on pose mot=ARGV[j]" "ARGV[j+1]" "..." "ARGV[i]. Alors on
   affiche l'aide allant de "[ ]{7}mot($| )" à "^$" ou "^[ ]{7}-fin"
   avec fin défini de sorte que mot ne soit pas un préfixe.

  En fait on bride la recherche de l'option à ARGV[i-1] ou ARGV[i-2]
  seulement, si bien que j=i, i-1 ou i-2.
*/
{
  int j,k,t;

  // enlève les arguments "-" de la liste des arguments

  for(t=j=0;t<=i;t++)
    if(strcmp(ARGV[j],"-")) j++;
    else ARGV[j]=ARGV[t],i--;
  j=i;

  DEBUG(
        for(t=0;t<=i;t++) printf("%s ",ARGV[t]);
        printf("\n");
        fflush(stdout);
        );

  do{ // calcule j=i, i-1 ou i-2
    if((i>0)&&(*ARGV[i-0]=='-')){ j=i-0; break; }
    if((i>1)&&(*ARGV[i-1]=='-')){ j=i-1; break; }
    if((i>2)&&(*ARGV[i-2]=='-')){ j=i-2; break; }
  }while(0);

  // construit mot

  NALLOC(char,mot,CMDMAX); VIDE(mot);
  for(t=j;t<=i;t++){
    strcat(mot,ARGV[t]);
    if(t<i) strcat(mot," ");
  }

  // construit fin (à faire seulement si j<i)
  // si ARGV[j]="-option abc xy"
  // alors fin="-option ([^a]|a[^b]|ab[^c]abc) ([^x]|x[^y])"

  NALLOC(char,fin,CMDMAX); VIDE(fin);
  int pos = 0;
  if(j<i){
    pos += sprintf(fin + pos, "%s (", ARGV[j]);
    t=j+1; k=0;
    while(ARGV[t][k]){
      pos += sprintf(fin + pos, "%.*s[^%c]|", k, ARGV[t], ARGV[t][k]);
      k++;
      if(ARGV[t][k]==0){
        if(t==i) break;
        pos += sprintf(fin + pos, "%s) (", ARGV[t]);
        t++; k=0;
      }
    }
    fin[strlen(fin)-1]=')';
  }

  // construit la commande s

  cmd_string s;
  pos = sprintf(s, "< MANUAL.txt ");

  cstring headingPrefix="[.]{4}", contentPrefix=" {5}";
  if(j!=i){
    headingPrefix="[.]{4}   ";
    contentPrefix=" {8}";
  }
  cmd_string script;
  sprintf (script, "\n\
/^%1$s[^. ]/ { lines[n++] = $0; }\n\
/^$/ { n = 0; } \n\
/^%1$s%3$s( |$)/ {\n\
  for (i = 0; i < n; i++) print lines[i];\n\
  while (getline && match($0, /^%1$s[^. ]/)) print $0;\n\
  do print $0; while (getline && ($0 ==  \"\" || $0 == \"....\" || match($0, /^%2$s/)))\n\
}\n", headingPrefix, contentPrefix, mot);
  pos += sprintf(s + pos, "awk '%s' | ", script);

  pos += sprintf(s + pos, "sed -E 's/^[.]{4}/    /g' | sed 's/!!!/   /g' | "
    "grep '' || echo \"Erreur : argument incorrect.\nAide sur %s non trouvée.\"", mot);
  system(s);

  free(mot);
  free(fin);
  exit(EXIT_SUCCESS);
}


cstring GetArgInc(int *i)
/*
  Retourne ARGV[i], s'il existe, puis incrémente i. Si l'argument
  n'existe pas ou si ARGV[i]="?", on affiche l'aide en ligne sur le
  dernier argument demandé et l'on s'arrête.
*/
{
  if(((*i)==ARGC)||(strcmp(ARGV[*i],"?")==0)) Grep((*i)-1);
  return ARGV[(*i)++];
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
  une aide est affichée sur ARGV[i] (avant incrémentation).  Cette
  fonction devrait être typiquement appellée lorsqu'on vérifie l'aide
  pour un graphe sans paramètre. Sinon c'est fait par GetArgInc().
*/
{
  (*i)++;
  if((*i!=ARGC)&&(strcmp(ARGV[*i],"?")==0)) Grep((*i)-1);
}


void Help(int i)
/*
  Affiche:
  - l'aide complète si ARGV[i] est "-help" ou "?", ou
  - les paragraphes contenant ARGV[i].
  Puis sort par exit().

  Utilise les commandes: sed, less, awk, sort.
*/
{
  NALLOC(char,s,CMDMAX);
  int pos = sprintf(s, "< MANUAL.txt ");
  i++;
  if((i==ARGC)||(ARGV[i][0]=='?'))
    strcpy(s + pos, "sed -e 's/^[.][.][.][.][.]*/    /g' | less"); /* aide complète */
  else{
    sprintf(s + pos, "awk 'BEGIN{x=\".....\"}/^[.]{4}./{x=$0} /%s/{if(x!=\".....\")print substr(x,5)}' | sort -u", ARGV[i]);
  }
  system(s);
  free(s);
  exit(EXIT_SUCCESS);
}


void ListGraphs(void)
/*
  Affiche les graphes disponibles et puis termine par exit(). Utilise
  les commandes: sed, grep.
*/
{
  system("< MANUAL.txt grep -P '^[.]{4}[^-.?[ ]' | sed 's/^[.][.][.][.]//g'");
  exit(EXIT_SUCCESS);
}


void Version(void)
/*
  Affiche la version du programme et puis termine par exit(). Utilise
  la commande: sed.
*/
{
  system("< MANUAL.txt sed -n 's/.*[-] v\\([0-9]*[.][0-9]*\\) [-].*/\\1/p'");
  exit(EXIT_SUCCESS);
}


void PipeDot(int j)
/*
  Gère l'option "-format dot<type>".

  Rem: on pourrait utiliser popen() au lieu de réécrire la ligne de
  commande et de lancer system(). Utilise la commande: dot.
*/
{
  CheckHelp(&j);j--; /* vérifie l'aide, ici ARGV[j]="dot<type>" */
  cstring type=ARGV[j]+3; /* type=<type> */
  ARGV[j] = "dot";

  /*
    On réécrit la ligne de commande :
    1. en remplaçant "-format dot<type>" par "-format dot"
    2. puis en ajoutant à la fin : "| dot -T<type> -K <filter>"
  */

  string s = MakeCMD(NULL, 0, ARGC); // ne pas libérer ce pointeur
  sprintf(s + strlen(s), " | dot -T %s -K %s", type, SETT.DOTFILTER);
  system(s);
  exit(EXIT_SUCCESS);
}


enum { CMD_VISU, CMD_VISUH, CMD_MAINCC };

void ExtendCmd(int manner, int j)
{
  CheckHelp(&j); j--; /* vérifie l'aide, ARGV[j]="-visu", "-visuh" ou "-maincc" */
  if((manner == CMD_VISU || manner == CMD_VISUH) && SETT.FORMAT==F_no) Erreur(24);

  cmd_string cmd_beg, cmd_end, full_cmd = "echo '?!ExtendCmd!?'";
  MakeCMD(cmd_beg, 0, j);
  MakeCMD(cmd_end, j+1, ARGC);
  switch (manner){
  case CMD_VISU:
    snprintf(full_cmd, CMDMAX, "%s -format %sdot %s | dot -Tpdf -K %s -o %s",
      cmd_beg, SETT.FORMAT==F_userdot ? "user" : "", cmd_end, SETT.DOTFILTER, GRAPH_PDF);
    break;
  case CMD_VISUH:
    snprintf(full_cmd, CMDMAX, "%s -format html %s > %s", cmd_beg, cmd_end, GRAPH_HTML);
    break;
  case CMD_MAINCC:
    snprintf(full_cmd, CMDMAX, "%s -check maincc | %s load - -fast %s", cmd_beg, ARGV[0], cmd_end);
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

