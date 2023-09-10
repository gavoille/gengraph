#include "util/misc.h"
#include "xy.h"
#include "graphs/graphs.h"
#include <gengraph-formats/format.h>
#include <gengraph-cli/settings.h>
#include <gengraph-cli/check.h>


/*
  TODO : Toutes ces fonctionnalités sont obsolètes et sont destinées à être remplacées
  par la fonctionnalité des graphes opérations. Les graphes n'auront alors plus de
  « générateur » mais seront conçus abstraitement à partir d'une fonction donnant ses
  arêtes. Les fonctionnalités de GenGraph devront se baser là-dessus. Il devrait
  y avoir plusieurs manières de fournir les arêtes (au moins : entre i et j ? et :
  prochaine arête ?), et les fonctionnalités devraient pouvoir en gérer plusieurs, ou
  bien utiliser une fonction de conversion.

  On devrait avoir un appel QUERY_INIT directement dans new_query() pour fixer les
  valeurs aléatoires, et un appel à QUERY_END dans free_query(). On pourrait aussi
  avoir des QUERY_INIT_* (et peut-être aussi QUERY_END_*) spécifiques en fonction du
  système que l'on veut utiliser (matrice d'adjacence ou liste d'arêtes).
*/


static void GenVertices(query const * Q)
/*
  Remplit le tableau GRAPH.V[i] donnant l'étiquette finale du sommet i et
  supprime certains des Q->n sommets suivant les valeurs Q->delv et Q->delv_n.
  Utilise aussi SETT.shift. Si Q->permute est vrai GRAPH.V[] est remplit d'une
  permutation aléatoire de SETT.shift+[0,n[. Si GRAPH.V[i]=-1 cela signifie
  que i a été supprimé (p). La fonction retourne le nombre final de sommets
  du graphe, c'est-à-dire le nombre d'étiquettes >=0. Si k sommets ont été
  supprimés, alors les valeurs de GRAPH.V[] sont dans SETT.shift+[0,n-k[.

  Initialise aussi le tableau GRAPH.VF[j], avec j=0...n-k, de sorte que
  GRAPH.VF[j]=i si GRAPH.VF[i] est le j-ème sommet non supprimé. Il est important
  que GRAPH.VF[] ait une taille de Q->n au départ. Un REALLOC() le
  redimensionne plus tard dans la fonction.
*/
{
  int const n = Q->n;

  ALLOC0(GRAPH.V, n); // GRAPH.V[i]=étiquette du sommet i, -1 si i est supprimé
  ALLOC(GRAPH.VF, n); // GRAPH.VF[j]=indice du j-ème sommet non supprimé

  // suppression de sommets
  if (Q->delv_n > 0){ // on supprime exactement Q->delv_n sommets
    for (int i = 0; i < n; ++i) GRAPH.VF[i] = i; // on va se servir temporairement de GRAPH.VF
    // les r premières valeurs de GRAPH.VF seront les sommets à supprimer
    int r = min(Q->delv_n, n); // r ne doit pas dépasser n
    for (int i = 0; i < r; ++i){
      int j = i + randomu(n - i); // ressemble à Permute() mais pas tout à fait !
      SWAP(GRAPH.VF[i], GRAPH.VF[j]);
    }
    for (int i = 0; i < r; ++i) GRAPH.V[GRAPH.VF[i]] = -1; // on supprime ces r sommets
  }
  if (Q->delv > 0.) { // on supprime chaque sommet avec proba Q->delv
    long const seuil = Q->delv * RAND_MAX;
    for (int i = 0; i < n; ++i) {
      if (GRAPH.V[i] >= 0 && random() <= seuil) GRAPH.V[i] = -1;
    }
  }
  int r = 0; // r=n-(nb de sommets supprimés)
  for (int i = 0; i < n; ++i) { // on remplit GRAPH.V et GRAPH.VF
    if (GRAPH.V[i] >= 0) {
      GRAPH.VF[r] = i;
      GRAPH.V[i] = r;
      ++r;
    }
  }

  // libère l'espace devenu inutile
  if (r != n) REALLOC(GRAPH.VF, r);

  // si on souhaite les labels d'origine, on ne permute rien
  if (Q->permute && abs(SETT.label) != 1) Permute(GRAPH.V, n);

  if (SETT.shift > 0) {
    for (int i = 0; i < r; ++i) {
      GRAPH.V[GRAPH.VF[i]] += SETT.shift;
    }
  }

  GRAPH.NF = r;
}


// constantes pour accélérer la boucle de génération des arêtes
typedef struct {
  long edgeThresh, redirThresh; // seuils dans [0 ; RAND_MAX]
} GenData;

static GenData genData;


static void GenEdges(query * Q)
/* Teste et affiche les O(n²) arcs ou arêtes possibles. */
{
  // dans le cas orienté avec boucles supprimées, il est nécessaire pour chaque arc de vérifier si ce n'est pas une boucle
  bool noLoopTest = !Q->directed || Q->loop != 0;
  // dans le cas non orienté avec boucles supprimées, on saute l'itération de la boucle (arête i-i)
  int const skip = Q->loop == 0 ? 1 : 0;
  for (int i = 0; i < Q->n; ++i) if (GRAPH.V[i] >= 0) { // pour tous les sommets existants
    for (int j = Q->directed ? 0 : i + skip; j < Q->n; ++j) { // pour tous les voisins possibles (supérieurs si non orienté)
      if (GRAPH.V[j] >= 0 && // si j existe ...
          (noLoopTest || i != j)) {
        Q->i = i, Q->j = j;
        QueryCall(Q, ADJ);
        if (((Q->loop == 2 && i == j) || // si boucle forcée
              (bool)Q->a != Q->not) && // Q->a devrait être changé en booléen...
            (Q->dele == 0. || random() <= genData.edgeThresh)) {
          // ici l'arête i-j devrait être sortie
          if (Q->redirect != 0. && random() <= genData.redirThresh) {
            int k = randomu(Q->n); // on redirige l'arête i-j vers i-k
            // on n'affiche l'arête que si k existe et si k<>i
            if (GRAPH.V[k] < 0 || k == i) continue;
            Q->i = min(i, k), Q->j = max(i, k); // il faut avoir i<j
          } else {
            Q->i = i, Q->j = j;
          }
          ++GRAPH.INC[Q->i]; // un voisin de plus pour i
          ++GRAPH.INC[Q->j]; // un voisin de plus pour j
          QueryOut(Q, ADJ); // sort l'arête i-j
        }
      }
    }
  }
}

static void GenEdgesFast(query * Q)
/* Ne teste que les arêtes de Q->G en O(m+n). */
{
  int const n = Q->G->n;
  for (int i = 0; i < n; ++i) if (GRAPH.V[i] >= 0) { // pour tous les sommets existants
    bool oddLoop = false; // dans un graphe symétrique, on prend une boucle sur deux
    int deg = Q->G->d[i];
    for (int t = 0; t < deg; ++t) {
      int j = Q->G->L[i][t];
      if ((!Q->G->sym || i <= j) && // si Q->G symétrique il faut i<=j
          GRAPH.V[j] >= 0 && // si j existe ...
          (i != j || (Q->loop != 0 && (!Q->G->sym || (oddLoop = !oddLoop)))) &&
          (Q->dele == 0. || random() <= genData.edgeThresh)) {
        if (Q->redirect != 0. && random() <= genData.redirThresh) { // si redirection
          j = randomu(n);
          if (GRAPH.V[j] < 0 || j == i) continue; // prochain voisin
        }
        ++GRAPH.INC[i]; // un voisin de plus pour i
        ++GRAPH.INC[j]; // un voisin de plus pour j
        Q->i = i, Q->j = j;
        QueryOut(Q, ADJ); // sort l'arête i-j avec i<j
      }
    }
  }
}

static void GenEvenMore(query * Q)
/*
  Génère les sommets et arêtes supplémentaires demandés par les options -star et -apex.
  FIXME : Le système est bancal pour les sommets : ils ne sont pas ajoutés aux champs
  généraux de GRAPH mais seulement dans un champ NEXTRA.
  Une solution plus maintenable serait d’avoir des graphes opérations star* et apex*.
*/
{
  int vNum = Q->n;
  if (Q->star > 0) { // Q->star nouveaux sommets pendants, répartis aléatoirement
    for (int i = 0; i < Q->star; ++i) {
      if (GRAPH.NF > 0) {
        Q->i = GRAPH.VF[randomu(GRAPH.NF)], Q->j = vNum;
        ++GRAPH.INC[Q->i]; // un voisin de plus
        ++GRAPH.INC[Q->j];
        QueryOut(Q, ADJ);
      } else {
        Q->i = vNum;
        QueryOut(Q, ISOL);
      }
      ++vNum;
    }
  } else if (Q->star < 0) { // -Q->star sommets pendants ajoutés à chaque sommet d’origine
    int nbLeafs = -Q->star;
    for (int i = 0; i < GRAPH.NF; ++i) {
      for (int j = 0; j < nbLeafs; ++j) {
        Q->i = GRAPH.VF[i], Q->j = vNum;
        ++GRAPH.INC[Q->i]; // un voisin de plus
        ++GRAPH.INC[Q->j];
        QueryOut(Q, ADJ);
        ++vNum;
      }
    }
  }
  int nbApex = abs(Q->apex);
  for (int i = 0; i < nbApex; ++i) { // |Q->apex| nouveaux sommets universels
    for (int j = 0; j < GRAPH.NF; ++j) {
      Q->i = GRAPH.VF[j], Q->j = vNum;
      ++GRAPH.INC[Q->i]; // un voisin de plus
      ++GRAPH.INC[Q->j];
      QueryOut(Q, ADJ);
    }
    ++vNum;
  }
  if (Q->apex > 0) { // clique
    int n = GRAPH.NF + nbApex;
    for (int i = GRAPH.NF; i < n; ++i) {
      for (int j = Q->directed ? GRAPH.NF : i; j < n; ++j) {
        if (i != j || Q->loop >= 2) {
          Q->i = i, Q->j = j;
          QueryOut(Q, ADJ);
        }
      }
    }
  }
  GRAPH.NEXTRA = vNum - Q->n;
}


static void GeneratorCore(query * Q)
/*
  Initialisation du graphe. Calcule Q->n avant la suppression
  éventuelle de sommets, lit le graphe Q->G si Q->fast, détermine
  Q->pos.(x,y) si graphe géométrique.

  Les fonctions (GenVertices, GenEdges...) appelées une seule fois sont statiques
  de sorte que le compilateur va probablement placer leur contenu directement
  au milieu de celui de GeneratorCore() au lieu de créer des fonctions séparées.
*/
{
  Q->seed = SETT.seed; // seed au moment de l'initialisation du graphe
  if (QueryCall(Q, INIT) && Q->error != GGERR_NOTHING) FatalError(Q->error); // exécute l'init, vérifie code erreur

  if (Q->genMode == GENMODE_INITONLY) {
    /* Génération par initialisation seulement : on s'arrête là.
       On ne fait pas QueryCall(Q, END) car cela risquerait de libérer le graphe Q->G.
       Or on veut conserver GRAPH.GF=Q->G précisément. */
    GRAPH.GF = Q->G; GRAPH.NF = Q->n;
    Q->adj = NULL;
    return;

  } else if (Q->genMode == GENMODE_LIST && Q->G == NULL) {
    QueryCall(Q, GRAPH); // on s'assure tout de suite qu'il y a une variante -fast
    if (Q->G == NULL) {  // (note : cela peut changer Q->n avec des graphes opérations sur des graphes non simples)
      FatalError(GGERR_NO_FAST_VARIANT, Q->gName);
    }
  }

  int initialFormat = SETT.format;
  if ((Q->genProd & GENPROD_OUTPUT) == 0) SETT.format = GG_F_NO;
  else if (SETT.format == GG_F_AUTO) SETT.format = GG_F_SIMPLE;

  if (SETT.pos && Q->pos == NULL) InitXY(Q); // il faut déterminer les positions (si pas déjà fait)

  GenVertices(Q); // initialise GRAPH.V, GRAPH.VF et GRAPH.NF=#sommets final

  ALLOC0(GRAPH.INC, Q->n); // au départ, que des sommets isolés (=deg 0)

  // initialise le format d'affichage
  QueryOut(Q, INIT);

  // constantes pour accélérer les tests de la boucle principale
  genData = (GenData){
    .edgeThresh = (1. - Q->dele) * RAND_MAX,
    .redirThresh = Q->redirect * RAND_MAX,
  };

  /*
    Génère les adjacences i-j en tenant compte des sommets isolés et
    des sommets supprimés. Les sommets isolés sont affichés en dernier
    pour l'option -redirect. On a toujours i<j lorsque l'arête
    i-j doit être sortie et que Q->directed=false.
  */
  (Q->genMode == GENMODE_LIST ? GenEdgesFast : GenEdges)(Q);

  GenEvenMore(Q); // -star et -apex

  // affiche les sommets isolés
  for (int i = 0; i < Q->n; ++i) {
    if (GRAPH.V[i] >= 0 && GRAPH.INC[i] == 0) {
      Q->i = i;
      QueryOut(Q, ISOL);
    }
  }

  // fin de l'affichage, doit être fait avant adj() avec QUERY_END
  QueryOut(Q, END); // calcule GRAPH.GF si CHECK.mode != CHECK_NONE

  if (CHECK.mode != CHECK_NONE && SETT.pos) { // mémorise Q->pos qui va être supprimé par adj() avec QUERY_END
    ALLOCZ(GRAPH.GF->pos, GRAPH.NF, Q->pos[GRAPH.VF[_i]]);
  }

  free(GRAPH.V);
  free(GRAPH.VF);
  free(GRAPH.INC);

  QueryCall(Q, END); // termine la fonction Q->adj()
  Q->adj = NULL;

  SETT.format = initialFormat;
}


void ExecQuery(query * Q)
{
  if (Q->genMode == GENMODE_INITONLY && CHECK.mode == CHECK_NONE) { // affichage d'un graphe en mode INITONLY
    Q->genMode = GENMODE_LIST;
  }
  GeneratorCore(Q);
  if (CHECK.mode != CHECK_NONE) {
    Check(Q);
  }
  free_query(Q);
}


void GenQueryGraph(query * Q)
/* Génère le graphe et le stocke dans Q->G, notamment pour -gen[c], -prop et -test. */
{
  if (Q->genMode == GENMODE_INITONLY && Q->G != NULL) { // graphe déjà présent
    return;
  }
  Q->genProd = GENPROD_MEM;
  GeneratorCore(Q);
  if (Q->G == GRAPH.GF) {
    Q->G = NULL;
  }
  query * Q2 = new_query();
  Q2->gName = Q->gName;
  Q2->seed = Q->seed;
  Q2->id = Q->id;
  Q2->directed = Q->directed;
  Q2->loop = 1;
  SWAP(*Q, *Q2);
  free_query(Q2);
  Q->adj = loaded;
  Q->G = GRAPH.GF;
  Q->genMode = GENMODE_INITONLY;
}
