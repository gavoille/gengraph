#include "algos.h"
#include "../util/misc.h"
#include "../util/sort.h"
#include "../conv.h"


static void StoreWeights(double * * W, int * counts, int d, int const L[d], double const inW[d])
/*
  Stocke dans W les poids inW du voisinage L. W est un double pointeur
  car on prend en charge les multigraphes. W et counts doivent être de
  taille n (le nombre de sommets du graphe) et counts doit être
  initialisé avec des zéros. counts est rendu tout à zéro. Complexité :
  O(d).
*/
{
  for (int a = 0; a < d; ++a) {
    ++counts[L[a]];
  }
  for (int a = 0; a < d; ++a) {
    int v = L[a];
    if (W[v] == NULL) {
      ALLOC(W[v], counts[v]);
      counts[v] = 0;
    }
    W[v][counts[v]] = inW[a];
    ++counts[v];
  }
  for (int a = 0; a < d; ++a) {
    counts[L[a]] = 0;
  }
}

static void RestoreWeights(double * * W, int * counts, int d, int const L[d], double outW[d])
/*
  Fait le contraire de StoreWeights : remet dans outW les poids stockés
  dans W pour le voisinage L.
*/
{
  for (int a = 0; a < d; ++a) {
    int v = L[a];
    outW[a] = W[v][counts[v]];
    ++counts[v];
  }
  for (int a = 0; a < d; ++a) {
    int v = L[a];
    free(W[v]);
    W[v] = NULL;
    counts[v] = 0;
  }
}

void SortGraph(graph * G)
/*
  Force le tri (même si G->sort vrai) des listes d'adjacence d'un graphe
  G, c'est-à-dire pour chaque sommet u, G->L[u] est une liste d'entiers
  triés par ordre croissant.

  Les petites listes sont triées avec un tri rapide en O(d×log(d)), les
  longues sont triées avec un tri par comptage en O(d+n).

  Si le tri rapide est utilisé à chaque fois, la complexité est à peu
  près de O(n+m*log(m/n)).

  La réassignation des valeurs des arêtes est prise en charge si
  G->W<>NULL.
*/
{
  if (G == NULL) return;
  NALLOC0(int, counts, G->n);
  double * * W = NULL;
  if (G->W != NULL) ALLOC(W, G->n);
  for (int u = 0; u < G->n; ++u) {
    if (W != NULL) StoreWeights(W, counts, G->d[u], G->L[u], G->W[u]);
    if (G->d[u] * lg(G->d[u]) < G->n) { // petit degré : tri rapide
      SORT_IF_NEEDED(G->L[u], G->d[u], fcmp_int);
    } else { // grand degré : tri par comptage
      SortInt(G->L[u], G->L[u], G->d[u], 0, &G->n, counts, SORT_INC);
    }
    if (W != NULL) RestoreWeights(W, counts, G->d[u], G->L[u], G->W[u]);
  }
  free(counts);
  free(W);
  G->sort = true;
}


void RemoveVertex(graph* G, int u)
/*
  Supprime toutes les occurrences du sommet u dans le graphe G non NULL,
  sans renuméroter les sommets et sans réallouer les listes. Après cet
  appel, les listes de G ne sont plus forcément triées, mais la liste de
  G->L[u] existe toujours. Simplement G->d[u] est à zéro.

  Effet de bord : modifie G->sort, G->d, G->L. Attention ! G->n n'est
  pas modifié.
*/
{
  int const du=G->d[u];
  int i,j,v,dv;
  G->d[u]=0;
  for(i=0;i<du;++i){
    v=G->L[u][i];
    dv=G->d[v];
    for(j=0;j<dv;j++)
      if(G->L[v][j]==u) G->L[v][j]=G->L[v][--dv];
    G->d[v]=dv;
  }
  G->sort=false;
}


static void SimplifyGraph(graph * G)
/* Ne garde qu'une seule occurrence de chaque arc, en O(n+m). */
{
  NALLOC0(bits_t, found, bitnslots(G->n));
  for (int u = 0; u < G->n; ++u) {
    int newA = 0;
    for (int a = 0; a < G->d[u]; ++a) {
      int v = G->L[u][a];
      if (!bit(found, v)) {
        G->L[u][newA] = v;
        ++newA;
        bit_on(found, v);
      }
    }
    if (newA != G->d[u]) {
      G->d[u] = newA;
      REALLOC(G->L[u], newA);
    }
    for (int a = 0; a < G->d[u]; ++a) {
      bit_off(found, G->L[u][a]);
    }
  }
  free(found);
}

void HalfGraph(graph* G, int code)
/*
  Transforme G en un graphe simple asymétrique (si G->sym) en ne gardant
  qu'une occurrence de chaque arc u->v tel que v<u si code=0 ou bien u<v
  si code=1. En particulier les boucles sont supprimées. Les listes
  d'adjacence sont aussi triées par ordre croissant et les tables
  raccourcies (realloc). Cela permet de faire des parcours de graphe
  deux fois plus rapidement, par exemple, pour vérifier qu'une
  coloration est propre. Le champ ->sym est mis à jour. L'exécution est
  plus rapide si code=0. G->W est géré.
*/
{
  if(G==NULL) return;

  SortGraph(G); // trie par ordre croissant les listes
  SimplifyGraph(G); // supprime les arêtes parallèles

  if(!G->sym) return;

  int const n=G->n;
  NALLOC(int,D,n); // tableau des nouveaux degrés

  for(int u=0;u<n;u++){
    int d=G->d[u], i;
    for(i=0;i<d;++i)
      if(G->L[u][i]>=u) break;
    if(code){ // il faut v>u
      while((i<d)&&(G->L[u][i]==u)) i++; // les boucles
      D[u]=G->d[u]-i;
      hm_memmove(G->L[u],G->L[u]+i,D[u]);
      if(G->W!=NULL) hm_memmove(G->W[u],G->W[u]+i,D[u]);
    }else{
      D[u]=i; // coupe la liste à i
    }
  }

  GraphRealloc(G,D); // modifie toutes les listes d'adjacence
  free(D);
  G->sym=false; // G est désormais asymétrique
}

void MakeGraphAsym(graph * G)
/*
  Rend G asymétrique en supprimant tous les arcs u->v tels que v<u.
  Contrairement à HalfGraph(), cette fonction ne fait pas de tri.
*/
{
  if (G == NULL || !G->sym) return;
  for (int u = 0; u < G->n; ++u) {
    int d = 0;
    for (int a = 0; a < G->d[u]; ++a) {
      int v = G->L[u][a];
      if (v >= u) {
        G->L[u][d] = v;
        ++d;
      }
    }
    REALLOC(G->L[u], d);
    G->d[u] = d;
  }
  G->sym = false;
}

void MakeGraphSym(graph * G)
/*
  Contraire de MakeGraphAsym() : duplique les arcs de G pour en faire un
  graphe symétrique. Utile pour faire une exploration en non orienté. Les
  boucles ne sont pas dupliquées.
*/
{
  if (G == NULL || G->sym) return;
  NALLOC0(int, d, G->n);
  for (int u = 0; u < G->n; ++u) {
    for (int a = 0; a < G->d[u]; ++a) {
      if (G->L[u][a] != u) {
        ++d[G->L[u][a]]; // on compte les degrés à rajouter
      }
    }
  }
  for (int u = 0; u < G->n; ++u) {
    REALLOC(G->L[u], G->d[u] + d[u]);
    d[u] = G->d[u];
  }
  for (int u = 0; u < G->n; ++u) {
    for (int a = 0; a < d[u]; ++a) {
      if (G->L[u][a] != u) {
        AddArc(G, G->L[u][a], u); // on ajoute les arcs
      }
    }
  }
  free(d);
  G->sym = true;
}


graph * ExtractSubgraph(graph const * G, int const T[], int k, int flags)
/*
  Construit, à partir d'un graphe G et d'une liste T de k sommets, un
  nouveau graphe S, renvoyé par la fonction, correspondant au
  sous-graphe de G induit par les sommets de T, ou de G\T si flags ne
  contient pas GRAPH_EXCLUSIVE. Les sommets du graphe S sont dans [0,k[
  (ou [0,n-k[ en mode exclusif).

  Effet de bord : S->pint1 est alloué si T<>NULL. Dans ce cas on renvoie
  dans S->pint1 un tableau X de taille G->n indiquant la renumérotation
  de G : pour tout sommet u de G (u dans [0,G->n[) S->pint1[u]<0 si u
  est un sommet absent de S et S->pint1[u]=d>=0 si u est numéroté d dans
  S. Le nombre d'arêtes S->m du graphe S renvoyé est à jour. L'ordre
  relatif des listes de G est préservé. En particulier, si G->sort,
  alors le sous-graphe sera aussi trié. G->sym est aussi copié.
*/
{
  if (G == NULL) return NULL;
  int const n = G->n;
  bool const inclusive = (flags & GRAPH_EXCLUSIVE) != GRAPH_EXCLUSIVE;
  int ns = inclusive ? k : n - k;

  NALLOCZ(int, X, n, inclusive ? -1 : 0);
  if (T != NULL) {
    for (int i = 0; i < k; ++i) {
      X[T[i]] = inclusive ? 0 : -1;
    }
  }
  int d = 0;
  for (int i = 0; i < n; ++i) {
    if (X[i] >= 0) {
      X[i] = d;
      ++d;
    }
  }
  // ici X[i]<0 si i est un sommet à supprimer
  // ici X[i]=d (>=0) si i doit être renuméroté en d

  graph * S = new_graph(ns);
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
      S->d[s] = 0;
      for (int i = 0; i < d; ++i) {
        int v = G->L[u][i];
        if (X[v] >= 0) AddArc(S, s, X[v]);
      }
      ++s;
    }
  }

  if ((flags & GRAPH_KEEP_TABLE) == GRAPH_KEEP_TABLE) {
    S->pint1 = X;
  } else {
    free(X);
  }
  S->m = S->sym ? m >> 1 : m;
  return S;
}


graph* Subdivision(pcg32_random_t* rng, graph* H, int k, int mode)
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
  long const m=CountEdges(H); // calcule le nombre d'arêtes de H
  if(m<1) return clone_graph(H); // rien à faire

  int* R;
  int n;

  // Construit un tableau R tq R[i] soit le nombre de fois où l'arête
  // i doit être subdivisée, i=0..m-1

  if(mode==SUBDIV_UNIF){ // subdivisions uniformes
    ALLOCZ(R,m,k); // R[i]=n
    n=H->n+k*H->m; // nombre de sommets du graphe final G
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

    int t, s; // sentinelle
    if(mode==SUBDIV_RAND) t=k+m-1, s=1;
    else if(mode==SUBDIV_RAND1){
      if(k<m) return clone_graph(H);
      t=k, s=0;
    }
    else FatalError(GGERR_INVALID_VARIANT_NUM, mode, "-op ", "subdiv");

    R=Dyck(rng,NULL,t,m-1,DYCK_BINOM); // tirage uniforme de m-1 valeurs 1 parmi t
    int i, j=0, e=0;
    for(i=0;i<t;++i) // calcule la longueur des blocs
      if(R[i]) R[j++]=i-e,e=i+s; // un bloc à chaque 1 trouvé
    R[j]=i-e; // pour le dernier bloc (comme s'il y avait eu un 1)
    n=H->n+k; // nombre de sommets du graphe final G
  }

  // Étant donné le tableau R, construit une subdivision de H où
  // l'arête i est subdivisée R[i] fois.

  graph* G=new_graph(n); // le graphe final
  G->sym=H->sym;

  int u;
  for(u=0;u<H->n;++u) ALLOC(G->L[u],H->d[u]);
  for(;u<n;++u) ALLOC(G->L[u],G->sym? 2:1);
  DegreesZero(G);

  int t=H->n, e=0; // t = prochain sommet à créer, e = indice de l'arête dans R
  void (*addEdge)(graph *G, int u, int v)=H->sym? AddEdge:AddArc;

  for(u=0;u<H->n;++u){ // parcourt toutes les arêtes de H
    for(int i=0;i<H->d[u];++i){
      int v=H->L[u][i]; // ici (u,v) est une arête de H
      if(H->sym && u>=v) continue; // pour garantir que u<v
      int s=u; // sommet d'origine
      for(int j=0;j<R[e];++j){ // pour chaque nouveau sommet
        addEdge(G,s,t);
        s=t;
        ++t;
      }
      addEdge(G,s,v); // connexion à v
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
  if (G->n<=0) return new_graph(0);
  if((k<0)||(G==NULL)||(col==NULL)) return NULL;

  int const n=G->n;
  int u,v,cu,cv,i,d;

  // matrice d'adjacence inférieure à 0
  NALLOC2B0(bool,M,k,k); // matrice d'adjacence du graphe des couleurs

  for(u=0;u<n;u++) // parcourt G et remplit la partie inférieure de M
    for(i=0,d=G->d[u];i<d;++i){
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


graph * RedirectEdges(pcg32_random_t * rng, graph const * G, double p)
/*
  Renvoie une copie de G dans laquelle chaque arête i->j est redirigée,
  avec une probabilité p, en i->k avec k choisi aléatoirement.
*/
{
  graph * H = clone_graph(G);
  MakeGraphAsym(H);
  for (int i = 0; i < H->n; ++i) {
    for (int a = 0; a < H->d[i]; ++a) {
      if (RAND01_r(rng) < p) {
        H->L[i][a] = randomu_r(rng, H->n);
      }
    }
  }
  return H;
}
