#include "misc.h"
#include "sort.h"


/*** Déclaré dans common.h ***/

extern inline double our_fmin(double x, double y);
extern inline double our_fmax(double x, double y);

extern inline void * ReallocChecked(void * buf, size_t nMemb, size_t membSz);
extern inline void * CallocChecked(size_t nMemb, size_t membSz);

void * Malloc2Checked(size_t dim1, size_t dim2, size_t membSz, size_t align)
/*
  Utilisé par ALLOC2(). Alloue une matrice carrée déclarée ainsi :
    type * * buf;

  Si dim1*sizeof(*buf) n'est pas un multiple d'align (qui doit valoir
  alignof(typeof(**buf))), on décale la première adresse *buf pour
  qu'elle soit correctement alignée (sur un système 64 bits, ce n'est
  normalement utile que pour le type long double ; sur 32 bits, c'est
  utile pour double et int64_t).

  On vérifie aussi si les calculs ne causent pas de dépassement sur
  les entiers (ce que calloc() fait tout seul, mais pas realloc()).
*/
{
  if (dim1 == 0 || dim2 == 0 || membSz == 0) return NULL;
  size_t const over = (dim1 * sizeof(void *)) % align,
    pad = over != 0 ? align - over : 0;
  if ((INTPTR_MAX - pad) / dim1 < sizeof(void *) || INTPTR_MAX / dim2 < membSz) FatalError(GGERR_NOT_ENOUGH_MEMORY);
  size_t const beg = dim1 * sizeof(void *) + pad,
    rowSz = dim2 * membSz;
  if ((INTPTR_MAX - beg) / dim1 < rowSz) FatalError(GGERR_NOT_ENOUGH_MEMORY);
  void * * buf = malloc(beg + dim1 * rowSz);
  if (buf == NULL) FatalError(GGERR_NOT_ENOUGH_MEMORY);
  char * ptr = (char *)buf + beg;
  for (size_t i = 0; i < dim1; ++i) {
    buf[i] = ptr;
    ptr += rowSz;
  }
  return buf;
}

void Free2(void * * buf, size_t dim1)
/* Utilisé par FREE2(). */
{
  if (buf != NULL) {
    for (size_t i = 0; i < dim1; ++i) free(buf[i]);
    free(buf);
  }
}

char * StrDup(char const * str)
/* strdup utilisant nos fonctions d'allocation et gérant le cas NULL. */
{
  if (str == NULL) {
    return NULL;
  }
  size_t size = strlen(str) + 1;
  NALLOC(char, copy, size);
  hm_memcpy(copy, str, size);
  return copy;
}

/*** Fin common.h ***/


extern inline uint64_t randomu_r(pcg32_random_t * rng, uint64_t k);
extern inline uint64_t randomu(uint64_t k);

extern inline void RandomChangePos(pcg32_random_t * rng, uint64_t seed, uint64_t oldPos, uint64_t newPos);

extern inline void _PermuteR(pcg32_random_t * rng, void * T, int n, int sz);


extern inline int lg(unsigned long n);


int UF_Find(int x, int* parent)
/*
  Routine FIND pour le problème d'UNION-FIND. Donne le représentant de
  x dans le tableau parent[] ou encore la racine de x dans la forêt
  couvrante donnée par la relation parent. Après un appel à UF_Find(),
  si r=UF_Find(x,parent), alors on a forcément parent[x]=r.

  Le temps total de m requêtes à UF_Find(), pour un tableau parent[]
  de taille n, est O(m*𝛼(n)) lorsqu'on utilise les heuristiques du
  rang (réalisée par UNION) et de la compression de chemin (réalisée
  par FIND). Ici 𝛼(n) est la fonction inverse d'Ackerman, et 𝛼(n)<=4
  en pratique.

  Ex: On utilise typiquement UF_Find() pour savoir si, lorsqu'on
  ajoute une arête à un graphe, on crée un cycle ou pas. Si on ne crée
  pas de cycle, il faut appeler UF_Union(x,y,parent,height).

  NALLOCZ(int,parent,n,_i);
  NALLOC0(int,height,n);

  for(u=...){
    for(v=...){ // pour chaque arête {u,v}
      x=UF_Find(u,parent); // x=représentant de u
      y=UF_Find(v,parent); // y=représentant de v
      if(x==y){ // il y a un cycle
        ...;
      }else{    // il n'y a pas de cycle
        ...;
        UF_Union(x,y,parent,height); // fusionne la composante de u et de v
      }
    }
  }
*/
{
  if(x!=parent[x]) parent[x]=UF_Find(parent[x],parent);
  return parent[x];
}

extern inline void UF_Union(int x, int y, int* parent, int* height);


int* Dyck(pcg32_random_t *rng, int* R, int n, int k, int code)
/*
  Utilise le rng fourni, ou le générateur d'aléatoire principal si
  NULL est fourni à la place.

  Construit de manière aléatoirement uniforme un mot de k-Dyck composé
  de n segments montant (codé par la lettre k), chacun de longueur k,
  et de kn pas descendant (codé par 0). On doit avoir n>0 et k>0.
  Suivant la valeur de code on peut obtenir des variantes, comme un
  mot binaire de longueur n ayant k valeurs à 1 (tirage uniforme).

                                 /\
                              /\/  \
  Exemple de mot de 2-Dyck   /      \
                             2 02 000

  Le résultat copié dans R est donc, en général, un mot de n+kn
  lettres composés de n valeurs k et de kn valeurs 0. La propriété
  d'un mot de k-Dyck est que tout préfixe possède au moins autant de
  pas montant que descendant. Le mot classique de Dyck (en bijection
  avec les arbres binaires) sont obtenus pour k=1, une suite de 0 et
  de 1.

  Le résultat est renvoyé et mis dans R, qui est alloué si R=NULL.
  Suivant la valeur de code on renvoit des variantes du mot de
  k-Dyck. Attention ! la taille de R, fonction de n et k, varie avec
  code (voir ci-dessous).

    code    taille  résultat
  --------------------------------------------------------------------
  DYCK_BINOM n      mot binaire ayant k valeurs à 1
  DYCK_WALK  n+nk   mot ayant n valeurs k et kn valeurs 0
  DYCK_WORD  n+nk   même mot mais décalé sur un minimum (mot de k-Dyck)
  DYCK_TREE  nk+1   arbre DFS à nk+1 noeuds
  DYCK_KTREE n+nk+1 arbre (k+1)-ary à n+nk+1 noeuds dont n de deg. k+1
  --------------------------------------------------------------------

  Exemple pour n=10 et k=3:
  code=DYCK_BINOM -> 0001010010

  Mot binaire de longueur n avec k valeurs 1. On peut obtenir dans R
  un sous-ensemble alétaoire de {0,...,n-1} à k éléments avec:

    int *R=Dyck(rng,NULL,n,k,DYCK_BINOM); // R[] = 0001010010
    for(i=j=0;i<n;++i) if(R[i]) R[j++]=i;
    REALLOC(R,j); // R[] = {3,5,8}

  Exemple pour n=5 et k=1:
  code=DYCK_WALK -> 0101001011
                                            3   4           3   4
                       /\/\                / \ / \           \ /
                    /\/    \/\        1   2   2   2   5     1 2 5
  code=DYCK_WORD -> 1011010010       / \ /         \ / \     \|/
  code=DYCK_TREE -> [-1,0,0,2,2,0]  0   0           0   0     0

  L'algorithme principal, en O(kn), consiste à tirer aléatoirement n
  valeurs k et k*n valeurs 0. On tire k avec une probabilité
  proportionelle au nombre de valeurs k restant à tirer sur le nombre
  total de valeurs restant à tirer. C'est un tirage aléatoire
  uniforme.

  L'arbre DYCK_TREE est construit de sorte que le mot de Dyck forme le
  parcours DFS de l'arbre: 1 on descend le long d'une arête, et 0 on
  en revient. NB: Si k>1, on fait comme si on avait k pas de 1. Les
  propriétés de cet arbre sont nombreuses. Par exemple:
   - R[0] = -1, car 0 est la racine.
   - nk = dernière feuille de l'arbre, R[nk] est donc sont père
   - si u-R[u]>1 alors u démarre une nouvelle branche

  L'arbre (k+1)-ary DYCK_KTREE est obtenu similairement par un DFS
  mais modifé comme suit: on pose d'abord tous les fils avant la
  récursion. Voici quelques exemples.

  Exemple pour n=2 et k=2: arbre ternaire à 2 sommets internes

                         /\           4 5 6
                      /\/  \           \|/
                     /      \         1 2 3
  code=DYCK_WORD  -> 2 02 000          \|/
  code=DYCK_KTREE -> [-1,0,0,0,2,2,2]   0

  Exemple pour n=3 et k=1: arbre binaire à 3 sommets internes
  code=DYCK_WORD  -> 110100
  code=DYCK_KTREE -> [-1,0,0,1,1,4,4]

        5   6
         \ /
      3   4
       \ /
        1   2
         \ /
          0

  Exemple pour n=3 et k=2: arbre ternaire à 3 sommets internes
  code=DYCK_WORD  -> 202200000
  code=DYCK_KTREE -> [-1,0,0,0,2,2,2,4,4,4]

      7 8 9
       \|/
        4 5 6
         \|/
        1 2 3
         \|/
          0

  Pour construire l'arbre (k+1)-ary (DYCK_KTREE) on procède selon un
  DFS modifié (on pose les fils avant la récursion), en lisant
  succéssivement les n+kn valeurs du mot de k-Dyck. Plus précisément,
  depuis le sommet courant u: si on lit k, on ajoute k+1 fils à u, le
  nouveau sommet courant devenant le 1er fils de u. Si on lit 0, on
  remonte les ancêtres de u jusqu'à trouver un ancêtre v dont le fils
  f menant à u ne soit pas le dernier fils (le (k+1)-ième). Le nouveau
  sommet courant est alors f+1. Pour déterminer si f est le dernier
  fils (ou pas) il suffit de tester si f%(k+1)=0 ou pas.
*/
{
  int const m=n+k*n; // longueur du mot de Dyck
  int *B; // mot de Dyck
  int i,r,s,t;

  if(R==NULL){
    int const sizes[] = {
        [DYCK_BINOM] = n,
        [DYCK_WALK] = m,
        [DYCK_WORD] = m,
        [DYCK_TREE] = m-n+1,
        [DYCK_KTREE] = m+1,
      };
    ALLOC(R,sizes[code]);
  }
  if((code==DYCK_BINOM)||(code==DYCK_WALK)) B=R;
  else ALLOC(B,m);

  /* DYCK_BINOM: on construit B contenant n-k valeurs 0 et k valeurs
   * 1. DYCK_WALK: on construit B contenant m-n valeurs 0 et n valeurs
   * k, commun à DYCK_WORD, DYCK_TREE et DYCK_KTREE.
   */

  // r = valeurs à écrire (1 ou k)
  // s = nombre total de valeurs à écrire dans B
  // t = nombre de valeurs r à tirer parmi les s

  if(code==DYCK_BINOM) r=1, s=n, t=k;
  else                 r=k, s=m, t=n;

  for(i=0;s>0;s--,i++){ // pour chaque case de B
    int q = rng == NULL ? (int)randomu(s) : (int)randomu_r(rng, s);
    if(q<t) B[i]=r,t--; // B[i] = r avec proba t/s
    else B[i]=0;
  }
  if((code==DYCK_BINOM)||(code==DYCK_WALK)) return R; // NB: ici R=B

  // cherche la position r dans B de la hauteur minimum
  // commun à DYCK_WORD, DYCK_TREE et DYCK_KTREE

  r=-1;
  int h=0;

  for(i=s=0;i<m;++i){
    s += B[i]? k : -1; // s=hauteur courante = +k ou -1
    if(s<h) h=s,r=i;   // h=hauteur minimum
  }
  r=(r+1)%m; // r = position recherchée

  switch(code){

  // DYCK_WORD: décale le mot de B et le met dans R
  case DYCK_WORD:
    for(i=0;i<m;++i) R[i]=B[(i+r)%m];
    break;

  // DYCK_TREE: décale et construit un arbre DFS, R[v]=parent du sommet v
  // Si k>1, on fait comme si on avait k pas de 1
  case DYCK_TREE:{
    int u=0; // u=dernier sommet visité (=racine)
    int v=1; // v=prochain sommet à visiter (=sommet 1)
    R[0]=-1; // père de la racine

    for(i=0;i<m;++i) // parcourt toutes les valeurs de B
      if(B[t=(i+r)%m])
        while(B[t]){ // tantque c'est > 0, on monte
          R[v]=u; // père de v=dernier sommet visité
          u=v++; // met à jour le dernier sommet visité
          B[t]--;
        }
      else u=R[u]; // si c'est un 0, on descend
    break;
  }

  // DYCK_KTREE: on a n nœuds internes de degré k+1
  case DYCK_KTREE:{
    int u=0,s=1; // u=sommet courant, indexe dans R
    R[0]=-1;     // père de la racine
    for(i=0;i<m;++i) // parcourt toutes les valeurs de B
      if(B[(i+r)%m]){
        for(t=0;t<=k;t++) R[s++]=u; // si on lit k, on pose k+1 fils
        u=s-t; // le nouveau sommet courant est le 1er fils = s-k-1=s-t
      }
      else{
        while(u%(k+1)==0) u=R[u]; // si on lit 0, on remonte tous les derniers fils
        u++; // le nouveau sommet courant est u+1
      }
    break;
  }
  }

  free(B);
  return R;
}


int IsGraphicalSeq(int const* S, int k)
/*
  Vérifie si la suite S = (n_0,d_0, n_1,d_1, ..., n_{k-1},d_{k-1})
  constituée de k couples est graphique ou pas, c'est-à-dire s'il
  existe au moins un graphe simple ayant exactement n_i sommets de
  degré d_i. On renvoie une valeur <0 si la séquence n'est pas
  graphique, et sinon on renvoie n = ∑_i n_i, c'est-à-dire le nombre
  de sommets du graphe. Les n_i et d_i de S sont quelconques. En
  particulier, les d_i ne sont pas forcément triés et différents.
  L'algorithme utilisé est en O(SORT(n,k))=O(k*log(k)).

  L'algorithme est basé sur le test d'Erdős and Gallai (1960) (voir
  aussi [Skiena08, p. 464]) qui ont prouvé qu'une suite d'entiers
  positifs (t_1,...,t_n) triée dans l'ordre décroissant est graphique
  ssi la somme est paire et la suite vérifie la propriété suivante
  pour chaque r=1..n-1:

  (1) ∑_{i=1}^r t_i <= r*(r-1) + ∑_{i=r+1}^n min{r,t_i}

  Attention! ici t_i est le degré du sommet i-1. Cette propriété se
  généralise aux graphes orientés. Tripathi et Vijay (2003) ont montré
  qu'il suffit de vérifier (1) pour les valeurs de r=1..n-1 telles que
  t_r > t_{r+1}, c'est-à-dire lorsque les t_i changent (voir
  [DF05]). On pourrait aussi se contenter de vérifier (1) pour les
  valeurs de r=1..R avec R = max{ r<n : t_r >= r }, mais on ne va pas
  vraiment utiliser R. (NB: R pourrait ne pas être défini si
  t_1=0. Mais dans ce cas la suite est graphique, puisque t_i=0 pour
  tous les i. On ne se servira pas de R.)

  Par exemple,

  i | 0 1   |t1|t2 t3 t4|      i | 0 1 2    |t1 t2|t3 t4 t5 t6|t7 t8|
  --+----   -------------   ou --+-------   -------------------------
  n | 1 3   |3 |1  1  1 |      n | 2 4 2    |4  4 |2  2  2  2 |1  1 |
  d | 3 1   r=1, car t1>t2     d | 4 2 1    r=2 et 6, car t2>t3 et t6>t7

  Dans un premier temps on calcule à partir de S les tableaux n[i] et
  d[i] de sorte que les d[i] soient strictement décroissant. Donc
  d[i]>d[i+1] et n[i] est le nombre total de sommets de degré d[i]. Il
  faut faire un tri puis regrouper les termes égaux. On met à jour k
  de sorte qu'il corresponde au nombre de degrés différents. Il suffit
  alors de tester (1) pour r = n[0], n[0]+n[1], ..., n[0]+...+n_[k-2],
  car t_{n[0]+...+n[j]} > t_{n[0]+...+n_[j+1]} pour tout j=0..k-2.

  Si on note r_j = n[0] +...+ n[j], il faut donc vérifier (1)
  seulement pour les valeurs de r suivantes: r_0, r_1,..., r_{k-2},
  soit les valeurs r_j pour j=0..k-2. On remarque que les n[j] degrés
  t_{r_j},...,t_{r_{j+1}-1} sont tous égaux à d[j]. Donc, en découpant
  les deux sommes de l'équation (1) en blocks de n[j] sommets
  consécutifs de même degré, on obtient:

  S1 = ∑_{i=1}^r_j t_i = ∑_{i=0}^j n[j]*d[j]   et
  S2 = ∑_{i=r_j+1}^n min{r_j,t_i} = ∑_{i=j+1}^k n[i]*min{r_j,d[i]}.

  L'équation (1) se réécrit donc, pour chaque j=0..k-2: S1 <= P + S2
  où P = r_j*(r_j-1), ou encore:

  (2) ∑_{i=0}^j n[j]*d[j] <= r_j*(r_j-1) + ∑_{i=j+1}^k n[i]*min{r_j,d[i]}

  Soit m = ∑_i n_i*d_i. On remarque aussi que l'équation (1) ou (2)
  est trivialement vraie dès que r*(r-1)>=m (ou r_j*(r_j-1)>=m) car le
  terme de gauche est toujours <= m. On s'arrête donc lorsque
  r>=(1+√(4m+1))/2. C'est important pour éviter de faire un produit
  r*(r-1) qui peut être très grand par rapport à m et dépasser la
  capacité des entiers (et produire un faux négatif). Par exemple pour
  k=1, n[0]=10^6 et d[0]=3 (un graphe cubic d'1 million de sommets),
  on a m = 3,000,000 et r*(r-1) ≃ 10^12 ...

*/
{
  if((S==NULL)||(k<=0)) return -1;

  int i,j,m,v;
  for(i=0;i<2*k;++i)
    if(S[i]<0) return -1; // une valeur <0 => pas graphique

  // range les valeurs de S dans n[i] et d[i]
  NALLOCZ(int,n,k,S[2*_i]);   // n[0] ... n[k-1]: les n_i
  NALLOCZ(int,d,k,S[2*_i+1]); // d[0] ... d[k-1]: les d_i
  QSORT2(d,n,k,fcmp_int_inv); // trie les valeurs par ordre décroissant

  /* fusionne les valeurs de d_i identiques pour avoir une séquence
     strictement décroissante */
  for(j=0,i=1;i<k;++i) // i=indice de lecture, j=indice d'écriture
    if(d[i]==d[j]) n[j]+=n[i];
    else j++,n[j]=n[i],d[j]=d[i];
  // ici on a écrit j+1 valeurs dans n[] et d[]
  k=j+1; // réajuste k, il n'a pas pu augmenter (même si k=1)

  m=0; // m = somme des degrés des sommets = ∑_i n_i*d_i
  v=0; // v = valeur retournée = nombre total de sommets = ∑_i n_i

  for(i=0;i<k;++i){
    m += n[i]*d[i];
    v += n[i];
  }

  if(m&1) v=-1; // somme de degré impaire => pas graphique
  else{ // somme des degrés paire
    // on doit vérifier, pour chaque j=0..k-2, que: S1 <= P + S2
    int rj=0; // rj = ∑_{i=0}^j n[i]
    int S1=0; // S1 = ∑_{i=0}^j n[i]*d[i]
    int S2,P; // S2 = ∑_{i=j+1}^k n[i]*min{r_j,d[i]}, P = r_j*(r_j-1)
    int const rmax=ceil( (1+sqrt(4*((double)m)+1))/2 ); // r>=rmax => r(r-1)>=m
    int const k1=k-1;

    for(j=0;j<k1;j++){ // étape j=0..k-2
      rj += n[j]; if(rj>=rmax) break; // => r_j*(r_j-1)>=m => équation vraie
      S1 += n[j]*d[j]; P=rj*(rj-1); if(S1<=P) continue; // S1<=P => équation vraie
      for(S2=0,i=j+1;i<k;++i) S2 += n[i]*min(rj,d[i]); // calcule S2
      if(S1>P+S2){ v=-1; break; } // équation fausse
    }
  }

  free(n);
  free(d);
  return v;
}
