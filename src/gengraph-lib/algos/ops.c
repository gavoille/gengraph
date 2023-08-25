#include "algos.h"
#include "../util/misc.h"
#include "../util/sort.h"
#include "../conv.h"
#include <gengraph-cli/cli.h>


void SortGraph(graph* G)
/*
  Force le tri (même si G->sort vrai) des listes d'adjacence d'un graphe
  G, c'est-à-dire pour chaque sommet u, G->L[u] est une liste
  d'entiers triés par ordre croissant.

  Les petites listes sont triées avec un tri rapide en O(d×log(d)),
  les longues sont triées avec un tri par comptage en O(d+n).

  Si le tri rapide est utilisé à chaque fois, la complexité est à peu près
  en O(n+m*log(m/n)).
*/
{
  if (G == NULL) return;
  NALLOC0(int, counts, G->n);
  for (int u = 0; u < G->n; ++u) {
    if (G->d[u] * lg(G->d[u]) < G->n) { // petit degré : tri rapide
      QSORT(G->L[u], G->d[u], fcmp_int);
    } else { // grand degré : tri par comptage
      for (int a = 0; a < G->d[u]; ++a) {
        ++counts[G->L[u][a]];
      }
      int a = 0;
      for (int v = 0; v < G->n; ++v) {
        while (counts[v] > 0) {
          G->L[u][a] = v;
          ++a;
          --counts[v];
        }
      }
    }
  }
  G->sort = true;
}

void SortGraphIfNeeded(graph* G)
/*
  Trie un graphe en commençant par vérifier s'il n'est pas déjà trié.
  Pour cela, la fonction fait potentiellement un parcours complet du graphe en O(n+m).
*/
{
  if (G == NULL || G->sort) return;
  for (int u = 0; u < G->n; ++u) {
    for (int i = 1; i < G->d[u]; ++i) {
      if (G->L[u][i - 1] > G->L[u][i]) {
        SortGraph(G);
        return;
      }
    }
  }
  G->sort = true;
}


void RemoveVertex(graph* G, int u)
/*
  Supprime toutes les occurrences du sommet u dans le graphe G non
  null, sans renuméroter les sommets et sans réallouer les
  listes. Après cet appel, les listes de G ne sont plus forcément
  triées, mais la liste de G->L[u] existe toujours. Simplement G->d[u]
  est à zéro.

  Effet de bord: modifie G->sort, G->d[.], G->L[.].
  Attention ! G->n n'est pas modifié.
*/
{
  int const du=G->d[u];
  int i,j,v,dv;
  G->d[u]=0;
  for(i=0;i<du;i++){
    v=G->L[u][i];
    dv=G->d[v];
    for(j=0;j<dv;j++)
      if(G->L[v][j]==u) G->L[v][j]=G->L[v][--dv];
    G->d[v]=dv;
  }
  G->sort=false;
}


void HalfGraph(graph* G, int code)
/*
  Transforme G en un graphe asymétrique (si G->sym)
  en ne gardant que les arcs u->v tels que v<u si code=0 ou
  bien tels que u<v si code=1. En particulier les boucles sont
  supprimées. Les listes d'adjacence sont aussi triées par ordre
  croissant et les tables raccourcies (realloc). Cela permet de faire
  des parcours de graphe deux fois plus rapidement, par exemple, pour
  vérifier qu'une coloration est propre. Le champ ->sym est mis à
  jour. L'exécution est plus rapide si code=0.
*/
{
  if(G==NULL || !G->sym) return;

  int const n=G->n;
  NALLOC(int,D,n); // tableau des nouveaux degrés

  SortGraph(G); // trie par ordre croissant les listes

  for(int u=0;u<n;u++){
    int d=G->d[u], i;
    for(i=0;i<d;i++)
      if(G->L[u][i]>=u) break;
    if(code){ // il faut v>u
      while((i<d)&&(G->L[u][i]==u)) i++; // les boucles
      memmove(G->L[u],G->L[u]+i,(G->d[u]-i)*sizeof(int));
      i=G->d[u]-i;
    }
    D[u]=i; // coupe la liste à i
  }

  GraphRealloc(G,D); // modifie toutes les listes d'adjacence
  free(D);
  G->sym=false; // G est désormais asymétrique
}

void MakeGraphAsym(graph * G)
/*
  Rend G asymétrique en supprimant tous les arcs u->v tels que v<u
  et en ne gardant qu'une boucle sur deux. Contrairement à HalfGraph(),
  cette fonction ne fait pas de tri.
*/
{
  if (G == NULL || !G->sym) return;
  for (int u = 0; u < G->n; ++u) {
    int d = 0;
    bool oddLoop = false;
    for (int a = 0; a < G->d[u]; ++a) {
      int v = G->L[u][a];
      if (v > u || (v == u && (oddLoop = !oddLoop))) {
        G->L[u][d] = v;
        ++d;
      }
    }
    REALLOC(G->L[u], d);
  }
}

void MakeGraphSym(graph * G)
/*
  Contraire de MakeGraphAsym() : duplique les arcs de G pour en faire un graphe symétrique.
  Utile pour faire une exploration en non orienté (Q->directed && !G->sym).
*/
{
  if (G == NULL || G->sym) return;
  NALLOC0(int, d, G->n);
  for (int u = 0; u < G->n; ++u) {
    for (int a = 0; a < G->d[u]; ++a) {
      ++d[G->L[u][a]];
    }
  }
  for (int u = 0; u < G->n; ++u) {
    REALLOC(G->L[u], G->d[u] + d[u]);
    d[u] = G->d[u];
  }
  for (int u = 0; u < G->n; ++u) {
    for (int a = 0; a < d[u]; ++a) {
      AddArc(G, G->L[u][a], u);
    }
  }
  free(d);
  G->sym = true;
}


graph * ExtractSubgraph(graph const * G, int const T[], int k, int flags)
/*
  Construit, à partir d'un graphe G et d'une liste T de k sommets, un
  nouveau graphe S, renvoyé par la fonction, correspondant au
  sous-graphe de G induit par les sommets de T (si inclusive) ou de G\T
  (si !inclusive). Les sommets du graphe S sont dans [0,k[ (ou [0,n-k[ si
  !inclusive). Renvoie NULL si le graphe résultant est vide.

  Effet de bord: S->pint1 est alloué si T<>NULL. Dans ce cas on
  renvoie dans S->pint1 un tableau X de taille G->n indiquant la
  renumérotation de G: pour tout sommet u de G (u dans [0,G->n[)
  S->pint1[u]=0 si u est un sommet absent de S et S->pint1[u]=d>0 si
  u est numéroté d-1>=0 dans S. Le nombre d'arêtes S->m du graphe S
  renvoyé est à jour. L'ordre relatif des listes de G est préservé. En
  particulier, si G->sort, alors le sous-graphe sera aussi
  trié. G->sym est aussi copié.
*/
{
  if (G == NULL) return NULL;
  int const n = G->n;
  bool const inclusive = !(flags & GRAPH_EXCLUSIVE);
  int ns = inclusive ? k : n - k;
  if (ns <= 0) return NULL;

  NALLOC(int, X, n);
  for (int i = 0; i < n; ++i) X[i] = inclusive ? -1 : 0;
  if (T != NULL) for (int i = 0; i < k; ++i) X[T[i]] = inclusive ? 0 : -1;
  int d = 0;
  for (int i = 0; i < n; ++i) {
    if (X[i] == 0) {
      X[i] = d;
      ++d;
    }
  }
  // ici X[i]<0 si i est un sommet à supprimer
  // ici X[i]=d (>=0) si i doit être renuméroté en d

  graph * S = new_graph(ns);
  DegreesZero(S);
  S->sort = G->sort;
  S->sym = G->sym;

  int s = 0, m = 0;
  for (int u = 0; u < n; ++u) {
    if (X[u] >= 0) {
      int d = G->d[u], ds = 0;
      for (int i = 0; i < d; ++i) {
        int v = G->L[u][i];
        if (X[v] >= 0) ++ds;
      }
      m += ds;
      ALLOC(S->L[s], ds);
      for (int i = 0; i < d; ++i) {
        int v = G->L[u][i];
        if (X[v] >= 0) AddArc(S, s, X[v]);
      }
      ++s;
    }
  }

  if (flags & GRAPH_KEEP_TABLE) S->pint1 = X;
  else free(X);
  S->m = S->sym ? m >> 1 : m;
  return S;
}


graph* Subdivision(graph* H, int n, int mode)
/*
  Renvoie une subdivision G du graphe H. La subdivision dépend de la
  valeur du mode. On renvoie une copie de H si H est sans arête.

  mode=SUBDIV_UNIF: subdivision uniforme de chacune des arêtes en n
  nouveaux sommets.

  mode=SUBDIV_RAND: la subdivision aura un total de n nouveaux sommets
  répartis aléatoirement parmi sur les arêtes de H.

  mode=SUBDIV_RAND1: comme SUBDIV_RAND mais chaque arête aura au moins
  un nouveau sommet, il faut donc n>=H->m.
*/
{
  int const m=CountEdges(H); // calcule le nombre d'arêtes de H
  if(m<1) return clone_graph(H); // rien à faire

  int i,j,e,u,v,s,t;
  int* R;

  // Construit un tableau R tq R[i] soit le nombre de fois dontoù l'arête
  // i doit être subdivisée, i=0..m-1

  if(mode==SUBDIV_UNIF){ // subdivisions uniformes
    ALLOCZ(R,m,n); // R[i]=n
    u=H->n+n*H->m; // nombre de sommets du graphe final G
  }
  else{ // subdivisions aléatoires
     // On tire aléatoirement m-1 valeurs 1 dans un mot binaire R de
     // longueur t=n+m-1 ou t=n, ce qui va créer m blocs. Pour le
     // dernier bloc, on fait comme s'il y avait un dernier 1 à la fin
     // de R. On réécrit ensuite au début de R, dans R[i], la longueur
     // du bloc i.

     // Ex: SUBDIV_RAND:
     // m=5, n=7, |R|=11, R = 00101100010 = [000 00 0 0000 00] -> R = 3,2,1,4,2
     // R[i] est le nombre de 0 avec le 1 dans chaque bloc

     // Ex: SUBDIV_RAND1:
     // m=5, n=6, |R|=10, R = 0010110001 = [00|0||000|] -> R = 2,1,0,3,0
     // R[i] est le nombre de 0 dans chaque bloc

    t=-1; // sentinelle
    if(mode==SUBDIV_RAND)   t=n+m-1,s=1;
    if(mode==SUBDIV_RAND1){ t=n, s=0; if(n<m) return clone_graph(H); }
    if(t<0) FatalError(GGERR_INVALID_VARIANT_NUM, GetCurInstrStr().s, mode);

    R=Dyck(NULL,t,m-1,DYCK_BINOM); // tirage uniforme de m-1 valeurs 1 parmi t
    for(e=i=j=0;i<t;i++) // calcule la longueur des blocs
      if(R[i]) R[j++]=i-e,e=i+s; // un bloc à chaque 1 trouvé
    R[j]=i-e; // pour le dernier bloc (comme s'il y avait eu un 1)
    u=H->n+n; // // nombre de sommets du graphe final G
  }

  // Étant donné le tableau R, construit une subdivision de H où
  // l'arête i est subdivisée R[i] fois.

  graph* G=new_fullgraph(u); // le graphe final

  t=H->n; // t = prochain sommet à créer
  s=t-1;  // s = dernier sommet créé
  e=0;    // e = indice de l'arête dans R

  for(u=0;u<H->n;u++){ // parcourt toutes les arêtes de H
    for(i=0;i<H->d[u];i++){
      v=H->L[u][i]; // ici (u,v) est une arête de H
      if(u>=v) continue; // pour garantir que u<v
      s=u; // sommet d'origine
      for(j=0;j<R[e];j++,t++){ // pour chaque nouveau sommet
        AddEdge(G,s,t);
        s=t;
      }
      AddEdge(G,s,v); // connexion à v
      e++; // arête suivante
    }
  }
  free(R);
  GraphRealloc(G,G->d);
  return G;
}


int *GreedyColor(graph* G, int* R)
/*
  Algorithme permettant de colorier de manière gloutonne un graphe G à
  n sommets. La complexité en temps est linéaire, i.e. O(n+m). Il faut
  G non NULL. On renvoie un tableau C[0..n[ où C[u] est la couleur du
  sommet u, un entier entre 0 et n-1. Le tableau R[0..n[ donne un
  ordre (inverse) de visite des sommets: On colorie le sommet u avec
  la plus petite couleur possible dans le graphe induit par les
  sommets situé après u dans R (on commence donc avec R[n-1]). Si
  R=NULL, alors l'ordre R[i]=i est utilisé. On renvoie dans G->int1 la
  couleur maximum utilisée (donc le nb de couleurs-1). Cette valeur
  vaut -1 si n<1.
*/
{
  int const n=G->n;
  int i,j,u,d,l,c;

  /*
    On utilise 3 tableaux:

    C[0..n[ = tableau final des couleurs, au départ =-1
    L[0..n-1[ = liste de couleurs utilisées par le sommet courant
    M[0..n-1[, M[i]=1 ssi la couleur i est utilisée par un voisin du
    sommet courant, au départ =0. On met une sentiennelle à M si bien
    que toujours on M[n-1]=0.
  */

  G->int1=-1;
  if(n<1) return NULL;
  NALLOCZ(int,C,n,-1);
  NALLOC0(int,M,n);
  i=n-1;
  NALLOC(int,L,i);

  for(;i>=0;i--){ // en partant de la fin
    u=(R==NULL)? i : R[i];
    d=G->d[u]; // d = deg(u)

    // on liste dans L et M les couleurs rencontrées
    for(j=l=0;j<d;j++){ // pour chaque voisin v de u
      c=C[G->L[u][j]]; // c=couleur du voisin v
      if(c>=0){ // voisin déjà colorié ?
        L[l++]=c; // on ajoute la couleur c à la liste
        M[c]=1; // la couleur c n'est pas à prendre
      }
    }

    // on cherche la 1re couleur à 1 (=non-rencontrée)
    j=0; while(M[j]) j++; // s'arrête toujours à cause de la sentiennelle
    C[u]=j; // j est la couleur recherchée pour u
    G->int1=max(G->int1,j); // couleur maximum rencontrée

    // il faut réinitialiser rapidement M
    for(j=0;j<l;j++) M[L[j]]=0; // on efface les 1 qu'on a mis dans M
  }

  free(L);
  free(M);
  return C;
}


graph* GraphOfColor(graph const* G, int* col, int k)
/*
  Renvoie un graphe C dont les sommets sont les entiers de [0,k[ (les
  valeurs du tableau col[] qui doit avoir une taille G->n) et les
  arêtes les paires uv telle qu'il existe une arête xy de G avec
  col[x]=u et col[y]=v. La valeur C->m est mise à jour, et les listes
  de C sont triées (C->sort vrai).
*/
{
  if((k<0)||(col==NULL)||(G==NULL)) return NULL;

  int const n=G->n;
  int u,v,cu,cv,i,d;

  // matrice d'adjacence inférieure à 0
  NALLOC2B(bool,M,k,k); // matrice d'adjacence du graphe des couleurs
  memset(M,0,k*sizeof(*M));

  for(u=0;u<n;u++) // parcourt G et remplit la partie inférieure de M
    for(i=0,d=G->d[u];i<d;i++){
      v=G->L[u][i];
      if(u<v){ // si cu=cv, on ne fait rien
        cu=col[u];
        cv=col[v];
        if(cu>cv) M[cu][cv]=true;
        if(cv>cu) M[cv][cu]=true;
      }
    }

  graph* C=Matrix2Graph(k,M);
  free(M);
  return C;
}


graph * LineGraph(graph const * rootG)
/* Renvoie le graphe adjoint (line graph) d'un graphe, en O(n+m×d) avec d le degré sortant maximum. */
{
  assert(rootG != NULL);

  int nbEdges = 0; // on compte le nombre d'arcs
  NALLOC(struct { int nbEdges; int * edges; }, incident, rootG->n);
  for (int i = 0; i < rootG->n; ++i) {
    nbEdges += rootG->d[i];
    ALLOC(incident[i].edges, rootG->d[i]); // numéros des arcs sortants (ou non orientés) du sommet i
    incident[i].nbEdges = 0;
  }
  if (rootG->sym) { // on confond symétrie et absence d'orientation, ce qui risque en fait de causer des plantages
    nbEdges /= 2;
  }
  NALLOC(couple, edges, nbEdges); // associe à chaque numéro d'arc ses extrémités
  int edgeNum = 0;
  for (int i = 0; i < rootG->n; ++i) {
    bool oddLoop = false; // dans le cas symétrique, on prend une boucle sur deux
    for (int neigh2 = 0; neigh2 < rootG->d[i]; ++neigh2) {
      int j = rootG->L[i][neigh2];
      if (!rootG->sym || i < j || (i == j && (oddLoop = !oddLoop))) {
        edges[edgeNum] = (couple){ i, j };
        assert(incident[i].nbEdges < rootG->d[i]);
        incident[i].edges[incident[i].nbEdges] = edgeNum;
        ++incident[i].nbEdges;
        if (rootG->sym) {
          assert(incident[j].nbEdges < rootG->d[j]);
          incident[j].edges[incident[j].nbEdges] = edgeNum;
          ++incident[j].nbEdges;
        }
        ++edgeNum;
      }
    }
  }
  assert(edgeNum == nbEdges);

  graph * lineG = new_graph(nbEdges);
  lineG->sym = rootG->sym;
  for (edgeNum = 0; edgeNum < nbEdges; ++edgeNum) {
    couple edge = edges[edgeNum];
    int skipSelf = lineG->sym ? (edge.i != edge.j ? 2 : 1) : 0;
    bool countBoth = skipSelf == 2;
    lineG->d[edgeNum] = 0;
    ALLOC(lineG->L[edgeNum], (countBoth ? incident[edge.i].nbEdges : 0) + incident[edge.j].nbEdges - skipSelf);
    int const vertices[] = { countBoth ? edge.i : -1, edge.j };
    for (int vNum = 0; vNum < ARRAY_SIZE(vertices); ++vNum) {
      int v = vertices[vNum];
      if (v >= 0) {
        for (int incid = 0; incid < incident[v].nbEdges; ++incid) {
          int edgeNum2 = incident[v].edges[incid];
          if (edgeNum2 == edgeNum && skipSelf > 0) {
            --skipSelf; // les boucles obtiennent des boucles : dans le cas non orienté, elles sont sautées une fois, pas plus
          } else {
            AddArc(lineG, edgeNum, edgeNum2);
          }
        }
      }
    }
  }

  free(edges);
  for (int i = 0; i < rootG->n; ++i) {
    free(incident[i].edges);
  }
  free(incident);

  return lineG;
}


static void LineComponentSpecCase(graph const * lineG, int lineNode1, int lineNode2, int nbNeighOfBoth, int neighOfBoth[])
/*
  Gère les cas particuliers de l'algorithme ILIGRA.
  Non encore implémenté...
*/
{
  CustomWarning("%s : cas non pris en charge.", GetCurInstrStr().s);
}

static bool RootOfComposedLineComponent(graph const * lineG, bool checkIsLineGraph,
    int nbDecEnds[], couple linesEnds[], int * nbRootNodes, int nodesBufs[][lineG->n], bits_t bitsBufs[][BITNSLOTS(lineG->n)],
    int const lineNode1)
/*
  Appelée par RootOfLineGraph() pour une composante connexe.
  N'alloue rien sur le tas. Renvoie faux si le graphe ne peut pas être un graphe ligne.
  La grosse partie consiste à traiter complètement le nœud-ligne donné en paramètre (lineNode1).
  Traiter un nœud-ligne consiste à déterminer quelle est son extrémité commune avec chacun de ses voisins.
  Ensuite, une boucle traite le reste de la composante connexe,
  car il est alors facile de traiter un nœud-ligne dont une extrémité est déjà décidée.
*/
{
  int nodesBufNum = 0;
  int nbHalfExamined = 0, * halfExamined = nodesBufs[nodesBufNum]; // liste des nœuds-lignes ayant nbDecEnds à 1
  ++nodesBufNum;
  #define firstEndFound(lineNodeExpr, end) \
    do { \
      int lineNode = lineNodeExpr; \
      halfExamined[nbHalfExamined] = lineNode, ++nbHalfExamined; \
      linesEnds[lineNode].i = end, nbDecEnds[lineNode] = 1; \
    } while (false)
  #define secondEndFound(lineNodeExpr, end) \
    do { \
      int lineNode = lineNodeExpr; \
      linesEnds[lineNode].j = end, nbDecEnds[lineNode] = 2; \
    } while (false)

  int const lineNode2 = lineG->L[lineNode1][0], // lineNode2 est un voisin de lineNode1
    rootNode1 = *nbRootNodes, rootNode2 = rootNode1 + 1;
  *nbRootNodes += 2;
  linesEnds[lineNode1] = (couple){ rootNode1, rootNode2 }; // lineNode1 est placé entre deux nouveaux nœuds
  nbDecEnds[lineNode1] = 2;
  firstEndFound(lineNode2, rootNode1);

  bits_t * isNeighOfOne = bitsBufs[0], // union des voisins de lineNode1 et de lineNode2
    * isNeighOfBoth = bitsBufs[1]; // intersection
  memset(bitsBufs, 0, 2 * sizeof(*bitsBufs));
  int nbNeighOfBoth = 0, * neighOfBoth = nodesBufs[nodesBufNum];
  ++nodesBufNum;
  for (int neigh = 0; neigh < lineG->d[lineNode2]; ++neigh) {
    BITSET(isNeighOfOne, lineG->L[lineNode2][neigh]);
  }
  for (int neigh = 0; neigh < lineG->d[lineNode1]; ++neigh) {
    int const lineNode3 = lineG->L[lineNode1][neigh];
    if (BITTEST(isNeighOfOne, lineNode3)) {
      BITSET(isNeighOfBoth, lineNode3);
      neighOfBoth[nbNeighOfBoth] = lineNode3;
      ++nbNeighOfBoth;
    } else { // nœud voisin de lineNode1 mais pas de lineNode2
      BITSET(isNeighOfOne, lineNode3);
      if (lineNode3 != lineNode2) {
        firstEndFound(lineNode3, rootNode2);
      }
    }
  }

  if (nbNeighOfBoth >= 1) {
    int neigh = nbNeighOfBoth; // indice dans neighOfBoth d'un nœud-ligne qui serait incident à rootNode2 (plutôt qu'à rootNode1)
    if (nbNeighOfBoth <= 2) {
      // s'il n'y a que deux voisins communs, il aurait au moins 5 voisins
      // et ils sont tous également voisins de lineNode1 ou lineNode2
      for (neigh = 0; neigh < nbNeighOfBoth; ++neigh) {
        int lineNode3 = neighOfBoth[neigh], nbNeigh = lineG->d[lineNode3];
        if (nbNeigh < 5) goto not_between_both1;
        for (int neigh2 = 0; neigh2 < lineG->d[lineNode3]; ++neigh2) {
          int lineNode4 = lineG->L[lineNode3][neigh2];
          if (!BITTEST(isNeighOfOne, lineNode4)) {
            goto not_between_both1;
          }
        }
        break; // trouvé
      not_between_both1: ;
      }
      if (neigh >= nbNeighOfBoth) { // non trouvé : cas particulier
        LineComponentSpecCase(lineG, lineNode1, lineNode2, nbNeighOfBoth, neighOfBoth);
      }
    } else {
      // s'il y a au moins trois voisins communs, il ne serait connecté à aucun des autres voisins
      // communs à lineNode1 et lineNode2, qui forment une clique
      bits_t * isInClique = bitsBufs[2];
      memset(isInClique, 0, sizeof(*bitsBufs));
      int lineNode3 = neighOfBoth[0]; // on commence par étudier le premier
      bool firstIsInClique = false;
      for (int neigh2 = 0; neigh2 < lineG->d[lineNode3]; ++neigh2) {
        int lineNode4 = lineG->L[lineNode3][neigh2];
        if (BITTEST(isNeighOfBoth, lineNode4)) {
          firstIsInClique = true; // il est connecté à un autre voisin : il est dans la clique
          BITSET(isInClique, lineNode4); // on marque tous les nœuds de la clique
        }
      }
      if (!firstIsInClique) {
        neigh = 0; // trouvé
      } else {
        for (neigh = 1; neigh < nbNeighOfBoth; ++neigh) {
          if (!BITTEST(isInClique, neighOfBoth[neigh])) {
            break; // trouvé
          }
        }
      }
    }
    if (neigh < nbNeighOfBoth) { // trouvé
      int lineNode3 = neighOfBoth[neigh];
      firstEndFound(lineNode3, rootNode2);
      BITCLEAR(isNeighOfBoth, lineNode3); // on retire le nœud de l'ensemble pour ne garder que la clique
      --nbNeighOfBoth;
      SWAP(neighOfBoth[neigh], neighOfBoth[nbNeighOfBoth]);
    }
  }

  if (checkIsLineGraph) {
    if (!IsClique(lineG, neighOfBoth, nbNeighOfBoth)) {
      return false;
    }
    int nbSpecificNeigh = 0, * specificNeigh = nodesBufs[nodesBufNum]; // voisins de lineNode1 sans neighOfBoth et sans lineNode2
    BITSET(isNeighOfBoth, lineNode2);
    for (int neigh = 0; neigh < lineG->d[lineNode1]; ++neigh) {
      int lineNode3 = lineG->L[lineNode1][neigh];
      if (!BITTEST(isNeighOfBoth, lineNode3)) {
        specificNeigh[nbSpecificNeigh] = lineNode3;
        ++nbSpecificNeigh;
      }
    }
    if (!IsClique(lineG, specificNeigh, nbSpecificNeigh)) {
      return false;
    }
  }
  for (int neigh = 0; neigh < nbNeighOfBoth; ++neigh) {
    firstEndFound(neighOfBoth[neigh], rootNode1); // les voisins communs restants sont incidents à rootNode1
  }

  while (nbHalfExamined > 0) { // traite le reste de la composante connexe
    --nbHalfExamined;
    int const lineNode3 = halfExamined[nbHalfExamined], newRootNode = *nbRootNodes;
    ++*nbRootNodes; // pour un nœud-ligne avec déjà une extrémité, on crée l'autre extrémité
    secondEndFound(lineNode3, newRootNode);
    int * touchedNeigh = nodesBufs[nodesBufNum], nbTouchedNeigh = 0;
    for (int neigh = 0; neigh < lineG->d[lineNode3]; ++neigh) {
      int lineNode4 = lineG->L[lineNode3][neigh]; // chaque nœud-ligne voisin a une nouvelle extrémité connue
      if (nbDecEnds[lineNode4] == 0) {
        firstEndFound(lineNode4, newRootNode);
      } else if (nbDecEnds[lineNode4] == 1 && linesEnds[lineNode3].i != linesEnds[lineNode4].i) {
        secondEndFound(lineNode4, newRootNode);
      } else {
        continue;
      }
      if (checkIsLineGraph) {
        touchedNeigh[nbTouchedNeigh] = lineNode4;
        ++nbTouchedNeigh;
      }
    }
    if (checkIsLineGraph && !IsClique(lineG, touchedNeigh, nbTouchedNeigh)) {
      return false;
    }
    while (nbHalfExamined > 0 && nbDecEnds[halfExamined[nbHalfExamined - 1]] != 1) {
      --nbHalfExamined; // les voisins traités ne sont éliminés du tableau qu'ici
    }
  }
  return true;

  #undef firstEndFound
  #undef secondEndFound
}

graph * RootOfLineGraph(graph const * lineG, bool checkIsLineGraph)
/*
  Renvoie le graphe racine d'un graphe ligne s'il en existe un et un seul.
  Le graphe ligne doit être simple et non orienté, sinon le résultat est imprévu (plantage possible).
  Définition du graphe racine :
  - Chaque nœud (dit nœud-ligne) de lineG devient une arête dans le graphe rootG renvoyé et réciproquement.
  - Chaque nœud voisin dans lineG devient une arête ayant une extrémité en commun dans rootG et réciproquement.
  - Il n'y a pas de nœud isolé.
  L'algorithme utilisé est ILIGRA (Inverse LIne GRaph Algorithm).
  Complexité temporelle : O(n) s'il n'est pas nécessaire de vérifier que le graphe est un graphe ligne, sinon O(m).
*/
{
  assert(lineG != NULL && lineG->sym);
  typedef int ints_for_nodes[lineG->n];
  typedef bits_t bits_for_nodes[BITNSLOTS(lineG->n)];
  NALLOC(ints_for_nodes, nodesBufs, checkIsLineGraph ? 3 : 2);
  NALLOC(bits_for_nodes, bitsBufs, 3); // pour plus de simplicité, on alloue tous les tableaux d'un coup
  graph * rootG = NULL;
  int nbRootNodes = 0;
  NALLOC0(int, nbDecEnds, lineG->n); // nombre d'extrémités identifiées (décidées) dans le graphe racine
  NALLOC0(couple, linesEnds, lineG->n); // identifiants des extrémités
  for (int lineNode = 0; lineNode < lineG->n; ++lineNode) {
    if (nbDecEnds[lineNode] >= 2) { // nœud-ligne déjà traité
    } else if (lineG->d[lineNode] <= 0) { // nœud-ligne isolé
      nbDecEnds[lineNode] = 2;
      linesEnds[lineNode] = (couple){ nbRootNodes, nbRootNodes + 1 };
      nbRootNodes += 2;
    } else {
      bool isLineGraph = RootOfComposedLineComponent(lineG, checkIsLineGraph, nbDecEnds, linesEnds, &nbRootNodes,
          nodesBufs, bitsBufs, lineNode);
      if (!isLineGraph) {
        goto let_it_free;
      }
    }
  }
  rootG = Edges2Graph(nbRootNodes, lineG->n, linesEnds);
let_it_free:
  free(bitsBufs);
  free(nodesBufs);
  free(linesEnds);
  return rootG;
}
