#include "util.h"
#include "args/args.h"
#include <gengraph/comput/misc.h>
#include <gengraph-formats/format.h>

#ifdef USE_WX
  #include <cwx/cwx.h>
#endif

#include <unistd.h>


void PrintInvocationCmd(HM_OStream * stream)
/*
  Écrit dans file la commande qui a appelé le programme.
  Les paramètres contenant des espaces sont mis entre apostrophes.
*/
{
  hm_printf(stream, strchr(ARGS.argv[0], ' ') != NULL ? "'%s'" : "%s", ARGS.argv[0]);
  for (int argNum = 1; argNum < ARGS.argc; ++argNum) {
    char const * arg = ARGS.argv[argNum];
    hm_printf(stream, strchr(arg, ' ') != NULL ? " '%s'" : " %s", arg);
  }
}

int OpenPathWithSystem(char const * dflEnvName, char const * path)
/*
  Tente d'ouvrir un fichier ou une URL avec le programme par défaut dans
  l'environnement. dflEnvName est le nom d'une variable d'environnement
  contenant éventuellement le chemin vers ce programme.

  Renvoie 0 si l'exécution s'est bien passée ou a été tentée dans un
  programme enfant. Renvoie 1 si elle a échoué, 2 si on est dans un
  programme enfant et qu'elle a échoué.
*/
{
  char const * dflOpener = getenv(dflEnvName); // on en essaie plein
  char const * const fileOpeners[] = { "open", "xdg-open", "cygstart", "termux-open", "start" };
  (void)path; (void)dflOpener; (void)fileOpeners;

  #if defined USE_WX
    #if defined _WIN32
      #define REDIR_NULL " 2> nul"
    #elif defined _POSIX_VERSION
      #define REDIR_NULL " 2> /dev/null"
    #else
      #define REDIR_NULL ""
    #endif

    char * cmd;
    bool success = false;
    if (dflOpener != NULL) {
      cmd = hm_asprintf("\"%s\" %s" REDIR_NULL, dflOpener, path);
      success = cwxShell(cmd);
      free(cmd);
    }
    for_array (char const *, opener, fileOpeners) {
      if (success) {
        break;
      }
      cmd = hm_asprintf("%s %s" REDIR_NULL, opener, path);
      success = cwxShell(cmd);
      free(cmd);
    }
    return success ? 0 : 1;

  #elif defined _POSIX_VERSION
    if (fork() <= 0) {
      if (dflOpener != NULL) {
        execlp(dflOpener, dflOpener, path, NULL);
        execl(dflOpener, dflOpener, path, NULL);
      }
      for_array (char const *, opener, fileOpeners) {
        execlp(opener, opener, path, NULL);
      }
      return 2;
    }
    return 0;

  #else
    return 1;
  #endif
}


#define NB_CHRONO 5 // nombre maximum de chronomètres

char const * TopChrono(int i)
/*
  Met à jour le chronomètre interne numéro i (i=0..NB_CHRONO-1) et
  renvoie un texte représentant le temps écoulé depuis le dernier appel
  à la fonction pour le même chronomètre. La précision dépend du temps
  mesuré. Elle varie entre la minute et le 1/1000e de seconde. Plus
  précisément le format est le suivant :

  1d00h00'  si le temps est > 24h (précision: 1')
  1h00'00"  si le temps est > 60' (précision: 1s)
  1'00"0    si le temps est > 1'  (précision: 1/10s)
  1"00      si le temps est > 1"  (précision: 1/100s)
  0"000     si le temps est < 1"  (précision: 1/1000s)

  Pour initialiser tous les chronomètres (dont le nombre vaut
  NB_CHRONO), il suffit d'appeler une fois la fonction, par exemple avec
  TopChrono(0). La durée maximale est limitée à 100 jours. Si une erreur
  se produit (durée supérieure ou erreur dans l'obtention du temps),
  alors on renvoie la chaîne "--error--".

  Exemple d'usage :

    TopChrono(0); // initialise le chrono numéro 0
    x=f(y);       // appel à une fonction
    printf("time=%s\n",TopChrono(0)); // affiche le temps écoulé

  clock() est limité à 72 minutes sur les systèmes 32 bits. Pour des
  durées en microsecondes mais plus beaucoup plus longues, on utilise
  clock_gettime() et le type int64_t. La macro PRId64 fournit le format
  pour printf (par exemple "lld").

  Si i<0, alors on utilise -i, et le chronomètre n'est pas réinitialisé.
*/
{
  bool reset = i >= 0;
  i = abs(i);
  assert(i < NB_CHRONO);

  static bool first = true;
  static char str[NB_CHRONO][10]; // assez grand pour "--error--", "99d99h99'" ou "23h59'59""

  #if defined USE_WX
    static int64_t prev[NB_CHRONO];

    int64_t now = cwxGetUTCTimeMillis();
    int err = 0;

  #elif defined _POSIX_VERSION
    static struct timespec prev[NB_CHRONO];

    struct timespec now;
    int err = clock_gettime(CLOCK_MONOTONIC, &now);

  #else
    static clock_t prev[NB_CHRONO];

    clock_t now = clock(); // ne gère que 72 minutes sur les systèmes 32 bits
    int err = now < 0 ? 1 : 0;
  #endif

  if (first) { // première fois
    for (int j = 0; j < NB_CHRONO; ++j) {
      prev[j] = now;
    }
    first = false;
  }

  // t=temps en ms écoulé depuis le dernier appel à TopChrono(i)
  #if defined USE_WX
    int64_t t = now - prev[i];
  #elif defined _POSIX_VERSION
    int64_t t = (int64_t)(now.tv_sec - prev[i].tv_sec) * 1000 + (now.tv_nsec - prev[i].tv_nsec) / 1000000;
  #else
    int64_t t = ((int64_t)now - prev[i]) * 1000 / CLOCKS_PER_SEC;
  #endif
  if (t < 0 || err != 0) {
    t = LONG_MAX; // temps erroné
  }

  if (reset) {
    prev[i] = now; // met à jour le chrono interne i, pour le prochain appel
  }

  char * s = str[i];
  if (t < 1000) { // t < 1"
    sprintf(s, "0\"%03" PRId64, t);

  } else if (t < 60 * 1000) { // t < 60"
    t /= 10; // centièmes de seconde
    sprintf(s, "%" PRId64 "\"%02" PRId64, t / 100, t % 100);

  } else if (t < 3600 * 1000) { // t < 1 h
    t /= 100; // dixièmes de seconde
    sprintf(s, "%" PRId64 "'%02" PRId64 "\"%" PRId64, t / 360, (t / 10) % 60, t % 10);

  } else if (t < 86400 * 1000) { // t < 24 h
    t /= 1000; // secondes (")
    sprintf(s, "%" PRId64 "h%02" PRId64 "'%02" PRId64 "\"", t / 3600, (t / 60) % 60, t % 60);

  } else if (t < (int64_t)144000 * 60000) { // t < 100 jours
    t /= 60000; // minutes (')
    sprintf(s, "%" PRId64 "d%02" PRId64 "h%02" PRId64 "'", t / 1440, (t / 60) % 24, t % 60);

  } else {
    return "--error--";
  }

  return s;
}


extern inline void Ruling(HM_OStream * out, char const * s, int n);

extern inline void Bar(HM_OStream * out);


void InitMainSeed(void)
/* Initialise le générateur d'aléatoire principal et sa graine. */
{
  uint64_t mask = SETT.seedBits >= 64 ? (uint64_t)-1 : ((uint64_t)1 << SETT.seedBits) - 1; // masque des bits à conserver dans la graine
  #ifdef _POSIX_VERSION
    FORMAT.mainSeed = (uint64_t)arc4random() << 32 | arc4random(); // initialisation vraiment aléatoire
  #else
    srand(time(NULL));
    int randBits = lg(RAND_MAX + 1ul);
    FORMAT.mainSeed = 0;
    for (int neededBits = sizeof(FORMAT.mainSeed) * CHAR_BIT; neededBits > 0; neededBits -= randBits) {
      FORMAT.mainSeed |= (uint64_t)rand() << (neededBits - randBits);
    }
  #endif
  FORMAT.mainSeed &= mask;
  pcg32_srandom(0, FORMAT.mainSeed); // arguments : position dans la séquence aléatoire, numéro de séquence
}


static void InitQuerySubRNGs(query * Q, pcg32_random_t * rng)
/*
  Fonction récursive pour initialiser les graines héritées. Chaque requête dont la graine
  n'est pas héritée fait barrage à la propagation de l'héritage de graine.
*/
{
  if (!Q->inheritedSeed) return;
  Q->seed = RAND64_r(rng);
  pcg32_srandom_r(&Q->rng, 0, Q->seed);
  pcg32_srandom_r(&Q->auxRng, 0, -Q->seed);
  for (size_t i = 0; i < Q->param.QLen; ++i) {
    InitQuerySubRNGs(Q->param.Q[i], &Q->auxRng);
  }
}

void InitQueryRNGs(query * Q)
/* Utilise Q->seed pour générer des graines pour les sous-requêtes dont la graine est héritée. */
{
  pcg32_srandom_r(&Q->rng, 0, Q->seed); // arguments : position dans la séquence aléatoire, numéro de séquence
  pcg32_srandom_r(&Q->auxRng, 0, -Q->seed);
  for (size_t i = 0; i < Q->param.QLen; ++i) {
    InitQuerySubRNGs(Q->param.Q[i], &Q->auxRng);
  }
}

void InitQuerySeeds(query * Q)
/* Initialise les générateurs d'aléatoire d'une requête et de ses sous-requêtes. */
{
  if (Q == NULL) return;
  Q->inheritedSeed = false;
  uint64_t mask = SETT.seedBits >= 64 ? (uint64_t)-1 : ((uint64_t)1 << SETT.seedBits) - 1; // masque des bits à conserver dans la graine
  Q->seed = RAND64() & mask;
  InitQueryRNGs(Q);
}


bool HasClosedGroupAtEnd(void)
/* Indique si la pile est terminée par un groupe fermé. */
{
  if (QSTACK.grpCur < 0) {
    return false;
  }
  group_separator lastSep = QSTACK.groupSeps[QSTACK.grpCur];
  return lastSep.type == GROUP_CLOSING && lastSep.pos > QSTACK.cur;
}

group_info GetCurrentGroupInfo(bool forGraph)
/*
  Fournit des informations sur le groupe actuel. Il s'agit du dernier
  groupe qui n'a pas été fermé, ou l'ensemble de la pile si tous les
  groupes ont été fermés (auquel cas cette fonction retourne sepIndex=-1
  et firstQ=0).

  Si forGraph=true, le groupe retourné est celui de
  QSTACK.stack[QSTACK.cur], ce qui est différent du groupe actuel si ce
  dernier est vide.
*/
{
  group_info info;
  int depth = 0;
  info.sepIndex = QSTACK.grpCur + 1;
  if (forGraph) {
    while (info.sepIndex > 0 && QSTACK.groupSeps[info.sepIndex - 1].pos > QSTACK.cur) {
      --info.sepIndex;
    }
  }
  do {
    --info.sepIndex;
    if (info.sepIndex < 0 || QSTACK.groupSeps[info.sepIndex].type == GROUP_OPENING) {
      --depth;
    } else {
      ++depth;
    }
  } while (depth >= 0);
  info.firstQ = info.sepIndex < 0 ? 0 : QSTACK.groupSeps[info.sepIndex].pos;
  info.nbQ = QSTACK.cur - info.firstQ + 1;
  return info;
}
