#include "graph.h"
#include "util.h"


int *SortGraph(graph* G, int code)
/*
  Force le tri (même si G->sort vrai) des listes d'adjacence d'un graphe
  G, c'est-à-dire pour chaque sommet u, G->L[u] est une liste
  d'entiers triés par ordre croissant. Le champ G->sort est mis à
  jour. L'algorithme effectue un simple appel à qsort(). Sa
  complexité est à peu près en O(n+m*log(m/n)).

  Si code=0, on s'arrête après l'étape du tri. Sinon, on lance une
  étape de vérification du graphe: présence de multi-arêtes, de
  boucles, etc.

  Le temps de la vérification est comparable à celui du tri. Le
  résultat de la vérification est un tableau de statistiques S de
  taille fixe (déclaré en static qui ne doit pas être libéré par
  l'appelant), ayant la signification suivante:

    S[0]=nombre de boucles
    S[1]=nombre de multi-arcs
    S[2]=nombre d'arcs (avec multi-arcs et boucles)
    S[3]=nombre d'adjacences non symétriques
    S[4]=nombre de voisins d'ID < 0
    S[5]=nombre de voisins d'ID ≥ n
    S[6]=1 ssi G est simple et non orienté
    S[7]=degré maximum
    S[8]=degré minimum
    S[9]=nombre de sommets isolés

  À l'issue de la vérification, G->sym est mise à jour.
*/
{
  if(G==NULL) return NULL;
  int const n=G->n;
  int u;

  // trie G
  for(u=0;u<n;u++)
    QSORT(G->L[u],G->d[u],fcmp_int);

  G->sort=true;
  if((code==0)||(n==0)) return NULL;

  // statistiques sur G
  static int S[10]; // static est important, car on fait return S
  int v,i,d,w;

  memset(S,0,sizeof(S)); // initialise les stats à 0, NB: sizeof(S)=40
  S[7]=S[8]=G->d[0]; // il faut G->d<>NULL

  for(u=0;u<n;u++){ // parcourt le graphe
    d=G->d[u]; S[7]=max(S[7],d); S[8]=min(S[8],d);
    S[9] += (d==0); // un sommet isolé
    S[2]+=d; // ajoute le nombre de voisins
    w=-1; // w=voisin précédant le voisin courant v
    for(i=0;i<d;i++){ // pour chaque voisin
      v=G->L[u][i];
      if(u==v) S[0]++; // une boucle
      if(v==w) S[1]++; // une multi-arête
      w=v; // mémorise le dernier voisin rencontré
      if(v<0){ S[4]++; continue; } // un voisin négatif
      if(v>=n){ S[5]++; continue; } // un voisin trop grand
      if(BSEARCH(&u,G->L[v],G->d[v],fcmp_int)==NULL) S[3]++; // un arc asymétrique
    }
  }

  S[6]=((S[0]+S[1]+S[3]+S[4]+S[5])==0); // vrai ssi G simple et non orienté
  G->sym=(S[3]==0);
  return S;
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
  int i,u,d;
  NALLOC(int,D,n); // tableau des nouveaux degrés

  SortGraph(G,0); // trie par ordre croissant les listes

  for(u=0;u<n;u++){
    d=G->d[u];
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
  vaut -1 si n<1.  */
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
  NALLOCZ(int,M,n,0);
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
{
/*
  Renvoie un graphe C dont les sommets sont les entiers de [0,k[ (les
  valeurs du tableau col[] qui doit avoir une taille G->n) et les
  arêtes les paires uv telle qu'il existe une arête xy de G avec
  col[x]=u et col[y]=v. La valeur C->m est mise à jour, et les listes
  de C sont triées (C->sort vrai).
*/
  if((k<0)||(col==NULL)||(G==NULL)) return NULL;

  int const n=G->n;
  int u,v,cu,cv,i,d;

  // matrice d'adjacence inférieure à 0
  NALLOC(int,Mptr,k*k); // matrice d'adjacence du graphe des couleurs
  NEQUIV2(int,M,k,k,Mptr);
  for(u=0;u<k;u++)
    for(v=0;v<u;M[u][v++]=0);

  for(u=0;u<n;u++) // parcourt G et remplit la partie inférieure de M
    for(i=0,d=G->d[u];i<d;i++){
      v=G->L[u][i];
      if(u<v){ // si cu=cv, on ne fait rien
        cu=col[u];
        cv=col[v];
        if(cu>cv) M[cu][cv]=1;
        if(cv>cu) M[cv][cu]=1;
      }
    }

  graph* C=Matrix2Graph(Mptr,k);
  free(Mptr);
  return C;
}


graph * LineGraph(graph const * rootG)
/* Renvoie le graphe adjoint (line graph) d'un graphe, en O((n+m)×d) avec d degré maximum. */
{
  assert(rootG != NULL);

  // on va stocker les numéros des arcs entrants et sortants à chaque sommet, on commence par compter leur nombre
  int nbEdges = 0;
  typedef struct { int nb; int * vals; } int_list; // nombre d'arcs, numéros de ces arcs
  NALLOC(arg_with_comma(struct { int_list in, out; }), incident, rootG->n); // in : arcs entrants ; out : arcs sortants
  for (int i = 0; i < rootG->n; ++i) {
    incident[i].in.nb = 0;
    incident[i].out.nb = rootG->d[i];
  }
  for (int i = 0; i < rootG->n; ++i) {
    for (int neig = 0; neig < rootG->d[i]; ++neig) {
      ++incident[rootG->L[i][neig]].in.nb;
    }
  }
  for (int i = 0; i < rootG->n; ++i) {
    ALLOC(incident[i].in.vals, incident[i].in.nb);
    ALLOC(incident[i].out.vals, incident[i].out.nb);
    nbEdges += incident[i].in.nb + incident[i].out.nb;
    incident[i].in.nb = incident[i].out.nb = 0;
  }
  nbEdges /= rootG->sym ? 4 : 2;

  NALLOC(couple, edges, nbEdges); // associe à chaque numéro d'arc ses extrémités
  int edgeNum = 0;
  for (int i = 0; i < rootG->n; ++i) {
    bool oddLoop = false; // dans le cas symétrique, on prend une boucle sur deux
    for (int neig = 0; neig < rootG->d[i]; ++neig) {
      int j = rootG->L[i][neig];
      if (!rootG->sym || i < j || (i == j && (oddLoop = !oddLoop))) {
        edges[edgeNum] = (couple){ i, j };
        incident[i].in.vals[incident[i].in.nb] = edgeNum;
        incident[j].out.vals[incident[j].out.nb] = edgeNum;
        ++incident[i].in.nb;
        ++incident[j].out.nb;
        ++edgeNum;
      }
    }
  }
  assert(edgeNum == nbEdges);
  DEBUG(
    for (int i = 0; i < rootG->n; ++i) {
      assert(incident[i].in.nb == incident[i].out.nb);
    }
  );

  graph * lineG = new_graph(nbEdges);
  lineG->sym = rootG->sym;
  int realEdgeNum = 0;
  for (edgeNum = 0; edgeNum < nbEdges; ++edgeNum) {
    couple edge = edges[edgeNum];
    bool countIn = lineG->sym && edge.i != edge.j;
    lineG->d[realEdgeNum] = (countIn ? incident[edge.i].in.nb + incident[edge.j].in.nb : 0) +
      incident[edge.i].out.nb + incident[edge.j].out.nb;
    ALLOC(lineG->L[realEdgeNum], lineG->d[realEdgeNum]);
    int neigNum = 0;
    int const vertices[] = { edge.i, edge.j };
    printf("[%d : %d %d]", edgeNum, edge.i, edge.j);
    for (int vNum = 0; vNum < ARRAY_SIZE(vertices); ++vNum) {
      int v = vertices[vNum];
      int_list * edges = countIn ? (int_list[]){ incident[v].in, incident[v].out } : (int_list[]){ incident[v].out };
      int nbLists = countIn ? 2 : 1;
      for (int lNum = 0; lNum < nbLists; ++lNum) {
        for (int incid = 0; incid < edges[lNum].nb; ++incid) {
          printf(" %d", edges[lNum].vals[incid]);
          lineG->L[realEdgeNum][neigNum] = edges[lNum].vals[incid];
          ++neigNum;
        }
        printf(" |");
      }
    }
    printf("\n");
    ++realEdgeNum;
  }

  free(edges);
  for (int i = 0; i < rootG->n; ++i) {
    free(incident[i].in.vals);
    free(incident[i].out.vals);
  }
  free(incident);

  return lineG;
}


graph * RootOfLineGraph(graph const * Hptr, bool checkIsLineGraph)
/*
  Renvoie le graphe racine d'un graphe adjoint s'il en existe un et un seul.
  Le graphe adjoint doit être simple, symétrique et connexe.
  Définition du graphe racine :
  - Chaque nœud de H devient une arête dans le graphe G renvoyé et réciproquement.
  - Chaque nœud voisin dans H devient une arête ayant une extrémité en commun dans G et réciproquement.
  - Il n'y a pas de nœud isolé.
  L'algorithme utilisé est ILIGRA (Inverse LIne GRaph Algorithm).
*/
{
  assert(Hptr != NULL && Hptr->sym);
  graph const H = *Hptr;
  bool isLineGraph = false;
  if (H.n <= 0) return NULL;
  int const node1 = 0;
  if (H.d[node1] <= 0) {
    return Edges2Graph(2, 1, (couple[]){ { 0, 1 } });
  }
  int const node2 = H.L[node1][0]; // node2 est un voisin de node1
  int const nbSlots = BITNSLOTS(H.n);
  NALLOC(bits_t, bits, nbSlots * 3); // pour plus de simplicité, on alloue 3 tableaux de bits d'un coup
  bits_t * N_w_b = bits;
  memset(N_w_b, 0xFF, nbSlots * sizeof(*N_w_b)); // nœuds non situés dans le graphe racine
  int N_h_len = 0, N_h_allocLen = 4;
  NALLOC(bits_t, N_h_b, BITNSLOTS(N_h_allocLen)); // nœuds dont une extrémité sur deux est identifiée dans le graphe racine
  NALLOC(struct { int n; int v; }, N_h, N_h_allocLen); // .v : numéro de l'extrémité identifiée, pour chaque nœud
  memset(N_h_b, 0, BITNSLOTS(N_h_allocLen) * sizeof(*N_h_b));
  #define N_h_add(node, node_v) \
    do { \
      if (N_h_len >= N_h_allocLen) { \
        N_h_allocLen *= 2, REALLOC(N_h_b, BITNSLOTS(N_h_allocLen)), REALLOC(N_h, N_h_allocLen); \
        memset(N_h_b + N_h_len, 0, BITNSLOTS(N_h_len) * sizeof(*N_h_b)); \
      } \
      BITSET(N_h_b, node), N_h[N_h_len].n = node, ++N_h_len, N_h[node].v = node_v; \
    } while (false)
  int nbNodes = 2, nbLinks = 0, nbAllocLinks = 4;
  NALLOC(couple, links, nbAllocLinks);
  #define add_link(i, j) \
    do { \
      if (nbLinks >= nbAllocLinks) nbAllocLinks *= 2, REALLOC(links, nbAllocLinks); \
      links[nbLinks] = (couple){ i, j }; ++nbLinks; \
    } while (false)
  add_link(0, 1); // lien correspondant à node1
  BITCLEAR(N_w_b, node1);
  N_h_add(node2, 0); // on connait une seule extrémité de node2
  BITCLEAR(N_w_b, node2);
  bits_t * N_neig_b = bits + nbSlots, * N_j_b = bits + nbSlots * 2;
  memset(N_neig_b, 0, nbSlots * sizeof(*N_neig_b)); // union des voisins de node1 et de node2
  memset(N_j_b, 0, nbSlots * sizeof(*N_j_b)); // voisins de node1 sans les voisins de node2
  int N_j_len = 0;
  NALLOC(int, N_j, H.n);
  for (int neig = 0; neig < H.d[node2]; ++neig) {
    BITSET(N_neig_b, H.L[node2][neig]);
  }
  for (int neig = 0; neig < H.d[node1]; ++neig) {
    int node = H.L[node1][neig];
    if (BITTEST(N_neig_b, node)) {
      BITSET(N_j_b, node);
      N_j[N_j_len] = node;
      ++N_j_len;
    } else {
      N_h_add(node, 1);
      BITCLEAR(N_w_b, node);
      BITSET(N_neig_b, node);
    }
  }
  if (N_j_len >= 1) {
    int i_n_u = N_j_len;
    if (N_j_len <= 2) {
      for (i_n_u = 0; i_n_u < N_j_len; ++i_n_u) {
        int n_u = N_j[i_n_u], nbNeig = H.d[n_u];
        if (nbNeig < 3) goto not_included;
        int stopAt = min(nbNeig, 5);
        for (int neig = 0; neig < stopAt; ++neig) {
          int n_u_2 = H.L[n_u][neig];
          if (!BITTEST(N_neig_b, n_u_2)) {
            goto not_included;
          }
          if (n_u_2 == node1 || n_u_2 == node2) {
            --nbNeig;
          }
        }
        if (nbNeig >= 3) break;
      not_included: ;
      }
      if (i_n_u >= N_j_len) {
        printf("(-check invlinegraph : cas non traité)\n");
        // InitSpecCases(H, node1, node2, n_u);
      }
    } else {
      for (i_n_u = 0; i_n_u < N_j_len; ++i_n_u) { // n'a pas la bonne complexité
        int n_u = N_j[i_n_u];
        for (int neig = 0; neig < H.d[n_u]; ++neig) {
          if (BITTEST(N_j_b, H.L[n_u][neig])) {
            goto not_isolated;
          }
        }
        break;
      not_isolated: ;
      }
    }
    if (i_n_u < N_j_len) {
      int n_u = N_j[i_n_u];
      N_h_add(n_u, 1);
      BITCLEAR(N_w_b, n_u);
      SWAP(N_j[i_n_u], N_j[N_j_len]);
      --N_j_len;
    }
  }
  for (int i = 0; i < N_j_len; ++i) {
    N_h_add(N_j[i], 0);
    BITCLEAR(N_w_b, N_j[i]);
  }
  if (checkIsLineGraph && false /* N_j non vide et non clique, voisins de node1 sans J non vide et non clique */) {
    goto let_it_free;
  }
  while (N_h_len > 0) {
    --N_h_len;
    int const node = N_h[N_h_len].n, nbNeig = H.d[node], node_v = N_h[node].v, v = nbNodes;
    BITCLEAR(N_h_b, node);
    ++nbNodes;
    add_link(v, node_v);
    /*int N_c[nbNeig], N_c_len = 0;
    if (checkIsLineGraph) {
      bits_t N_c_b[nbSlots];
      memset(N_c_b, 0, sizeof(N_c_b));
    }*/
    for (int i = 0; i < nbNeig; ++i) {
      int n_r = H.L[node][i];
      if (BITTEST(N_h_b, n_r) && node_v != N_h[n_r].v) {
        add_link(N_h[n_r].v, v);
        BITCLEAR(N_h_b, n_r);
        --N_h_len;
        SWAP(N_h[n_r], N_h[N_h_len]);
      } else if (BITTEST(N_w_b, n_r)) {
        N_h_add(n_r, v);
        BITCLEAR(N_w_b, n_r);
      } else {
        continue;
      }
      /*if (checkIsLineGraph) {
        BITSET(N_c_b, n_r);
        N_c[N_c_len] = n_r;
        ++N_c_len;
      }*/
    }
    if (checkIsLineGraph && false /* N_c non vide et non clique */) {
      goto let_it_free;
    }
  }
  isLineGraph = true;
let_it_free:
  free(N_j);
  free(bits);
  free(N_h_b);
  free(N_h);
  graph * G = isLineGraph ? Edges2Graph(nbNodes, nbLinks, links) : NULL;
  free(links);
  return G;
}
