#include "cli.h"
#include "settings.h"
#include "graph_output.h"


cli_data CLI = {};


cmd_string GetInvocationCmd(void)
/*
  Fournit la commande qui a appelé le programme.
  Les paramètres contenant des espaces sont mis entre apostrophes.
*/
{
  cmd_string cmd;
  int pos = sprintf(cmd.s, strchr(CLI.argv[0], ' ') != NULL ? "'%s'" : "%s", CLI.argv[0]);
  for (int argNum = 1; argNum < CLI.argc; ++argNum) {
    cstring arg = CLI.argv[argNum];
    pos += sprintf(cmd.s + pos, strchr(arg, ' ') != NULL ? " '%s'" : " %s", arg);
  }
  return cmd;
}


#define CHRONOMAX 5 // nombre maximum de chronomètres

cstring TopChrono(int i)
/*
  Met à jour le chronomètre interne numéro i (i=0..CHRONOMAX-1) et
  renvoie un texte représentant le temps écoulé depuis le
  dernier appel à la fonction pour le même chronomètre. La précision
  dépend du temps mesuré. Elle varie entre la minute et le 1/1000e de
  seconde. Plus précisément le format est le suivant :

  1d00h00'  si le temps est > 24h (précision: 1')
  1h00'00"  si le temps est > 60' (précision: 1s)
  1'00"0    si le temps est > 1'  (précision: 1/10s)
  1"00      si le temps est > 1"  (précision: 1/100s)
  0"000     si le temps est < 1"  (précision: 1/1000s)

  Pour initialiser tous les chronomètres (dont le nombre vaut CHRONOMAX),
  il suffit d'appeler une fois la fonction, par exemple avec TopChrono(0).
  La durée maximale est limitée à 100 jours. Si une erreur se produit
  (durée supérieure ou erreur dans l'obtention du temps), alors on renvoie
  la chaîne "--error--".

  Exemple d'usage :

    TopChrono(0); // initialise le chrono numéro 0
    x=f(y);       // appel à une fonction
    printf("time=%s\n",TopChrono(0)); // affiche le temps écoulé

  clock() est limité à 72 minutes sur les systèmes 32 bits. Pour des durées
  en microsecondes mais plus beaucoup plus longues, on utilise clock_gettime()
  et le type int64_t. La macro PRId64 fournit le format pour printf (par exemple "lld").

  Si i<0, alors on utilise -i, et le chronomètre n'est pas réinitialisé.
*/
{
  bool reset = i >= 0;
  i = abs(i);
  if (i >= CHRONOMAX) FatalError(GGERR_INVALID_CHRONO_NUM);

  static bool first = true;
  static char str[CHRONOMAX][10];
  static struct timespec last[CHRONOMAX];

  struct timespec now;
  int err = clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &now);

  if (first) { // première fois
    for (int j = 0; j < CHRONOMAX; ++j) {
      last[j] = now;
    }
    first = false;
  }

  // t=temps en ms écoulé depuis le dernier appel à TopChrono(i)
  int64_t t = (int64_t)(now.tv_sec - last[i].tv_sec) * 1000 + (now.tv_nsec - last[i].tv_nsec) / 1000000;
  if (t < 0 || err != 0) t = LONG_MAX; // temps erroné

  if (reset) last[i] = now; // met à jour le chrono interne i, pour le prochain appel

  string s = str[i];
  if (t < 1000) { // t<1"
    sprintf(s, "0\"%03" PRId64, t);

  } else if (t < 60 * 1000) { // t<60"
    t /= 10; // centièmes de seconde
    sprintf(s, "%" PRId64 "\"%02" PRId64, t / 100, t % 100);

  } else if (t < 3600 * 1000) { // t<1h
    t /= 100; // dixièmes de seconde
    sprintf(s, "%" PRId64 "'%02" PRId64 "\"%" PRId64, t / 360, (t / 10) % 60, t % 10);

  } else if (t < 86400 * 1000) { // t<24h
    t /= 1000; // secondes (")
    sprintf(s, "%" PRId64 "h%02" PRId64 "'%02" PRId64 "\"", t / 3600, (t / 60) % 60, t % 60);

  } else if (t < (int64_t)144000 * 60000) { // t<100 jours
    t /= 60000; // minutes (')
    sprintf(s, "%" PRId64 "d%02" PRId64 "h%02" PRId64 "'", t / 1440, (t / 60) % 24, t % 60);

  } else {
    return "--error--";
  }

  return s;
}


extern inline void ruling(cstring s, int n);
extern inline void bar(void);


cstring millier(long i)
/*
  Renvoie une chaîne de caractères correspondant à l'entier long i
  écrit avec le séparateur des milliers ','. Ne pas faire de free()
  sur le pointeur renvoyé.

  Ex: > printf("n=%s\n",millier(-123456789));
      > n=-123,456,789
*/
{
  static char r[64];
  string p,s=r; // r=résultat final, s=r ou r+1 si i<0
  int n;

  snprintf(r,ARRAY_SIZE(r),"%li",i); // écrit i dans r
  if(i<0) s++; // si i<0, r="-123..."
  n=strlen(s); // n=longueur(r) sans le signe
  p=s+n-3;
  n=4; // 3 derniers chiffres et caractère nul de fin

  while(p>s){
    memmove(p+1,p,n*sizeof(*p));
    *p=',';
    n+=4; // 3 chiffres et le séparateur
    p-=3; // paquet de 3 chiffres
  }

  return r;
}
