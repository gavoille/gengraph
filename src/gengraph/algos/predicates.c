#include "algos.h"
#include "../comput/misc.h"
#include "../comput/sort.h"
#include "../comput/sets.h"
#include "../query.h"
#include "../comput/conv.h"
#include "exploration.h"


bool IsSameGraph(query * Q1, query * Q2)
/*
  Indique si Q1 et Q2 ont le même nombre de sommets et les mêmes arêtes.
  Q1 et Q2 ne doivent pas être seulement isomorphes mais identiques,
  avec les mêmes numéros de sommets, quoique les arêtes peuvent être
  ordonnées différemment dans les listes d'adjacence. Pour chaque mode
  -fast, cette fonction utilise QueryList.
*/
{
  QueryInit(Q1);
  QueryInit(Q2);
  if (Q1->n != Q2->n || Q1->directed != Q2->directed) {
    return false;
  }

  if (!Q1->fast || !Q2->fast) {
    if (Q1->fast) {
      swap(&Q1, &Q2);
    } else if (!Q2->fast) {
      // mode non -fast pour les deux requêtes
      for (int i = 0; i < Q1->n; ++i) {
        for (int j = Q1->directed ? 0 : i; j < Q1->n; ++j) {
          if (QueryAdj(Q1, i, j) != QueryAdj(Q2, i, j)) {
            return false;
          }
        }
      }
      return true;
    }

    // seule Q2 est en mode -fast ;
    // cela permet de tester si QueryList et QueryAdj génèrent bien le même graphe
    NALLOC0(int, neighCount, Q1->n);
    bool same = true;
    for (int i = 0; i < Q1->n && same; ++i) {
      QueryList(Q2, i);
      for (int a = 0; a < Q2->d; ++a) {
        ++neighCount[Q2->L[a]];
      }
      free(Q2->L);
      for (int j = Q1->directed ? 0 : i; j < Q1->n; ++j) {
        if (QueryAdj(Q1, i, j) != neighCount[j]) {
          same = false;
          break;
        }
        neighCount[j] = 0;
      }
    }
    free(neighCount);
    return same;
  }

  // mode -fast pour les deux requêtes, algorithme en O(n+m)
  NALLOC0(int, neighCount, Q1->n); // associe à chaque sommet le nombre d'arêtes allant de i vers lui
  bool same = true;
  for (int i = 0; i < Q1->n && same; ++i) {
    QueryList(Q1, i);
    QueryList(Q2, i);
    if (Q1->d != Q2->d) {
      same = false;
    } else {
      for (int a = 0; a < Q1->d; ++a) {
        ++neighCount[Q1->L[a]];
        --neighCount[Q2->L[a]];
      }
      for (int a = 0; a < Q1->d; ++a) {
        if (neighCount[Q1->L[a]] != 0) {
          same = false;
          break;
        }
      }
    }
    free(Q1->L);
    free(Q2->L);
  }
  free(neighCount);
  return same;
}


static int fcmp_profile(void const *P, void const *Q)
/*
  Compare deux profils. Les profils de plus grande longueur sont classés
  avant les plus courts, ceux-ci étant plus discriminants.
*/
{
  int *const *p=P, *const *q=Q;
  int *A=*p, *B=*q;

  if(*A>*B) return -1; // si longueur(A)>longueur(B), alors A<B
  if(*A<*B) return 1; // si longueur(A)<longueur(B), alors A>B
  // ici, profils de même longueur n=A[0]

  int n=*A; // surtout ne pas utiliser A[1]

  for(int u=2;u<n;u++){
    if(A[u]<B[u]) return -1;
    if(A[u]>B[u]) return 1;
  }

  return 0;
}

int *Isomorphism(graph* G, graph* H)
/*
  Renvoie un tableau P <> NULL ssi G est isomorphe à H. Si tel est le
  cas, le tableau P indique le morphisme de H vers G. Après l'appel,
  le graphe H est modifié: ses listes sont triées si H->sort (sauf si
  G=H - même pointeur). Le graphe G n'est par contre pas
  modifié. Dans H->int1 est retourné le nombre de tests effectués.
  Moins le graphe possède de symétrie, plus faible est le nombre de
  tests (et rapide est la fonction).

  On applique l'algorithme suivant. Pour chacun des deux graphes et
  chaque sommet u, on calcule son "profile" un tableau noté
  profile[u]: profile[u][i+2] = le nombre de sommets à distance i de
  u, en commençant à partir de i=1. Donc, profile[u][3] est le degré
  de u. Ceci est calculé par un simple BFS, les indices 0,1,2 étant
  réservés. On utilise profile[u][0] pour coder la taille du tableau
  profile[u], profile[u][1] pour stocker le nom de u (plutôt que le
  nombre de sommet à distance 0 qui est toujours 1) et profile[u][2]
  pour stocker la longueur du plus petit cycle passant par u. Cette
  dernière information étant calculée "gratuitement" par le BFS.

  On ordonne ensuite les sommets des graphes suivant les profiles des
  sommets avec qsort(). On ne renumérote pas les sommets dans le
  graphe, mais plutôt on donne un ordre: c'est possible avec qsort()
  car le nom original u est dans profile[u][1] le sommet u. Si bien
  que profile[i][1] sera le sommet u de rang i. On priviligie les
  profiles le grande taille (que l'on classe en premier) ce qui est
  plus discriminant. Les isomorphismes (=permutations) à tester ne
  concernent que les sommets de même profile. On construit les
  contraintes dans un tableau C, C[j] indiquant que les sommets de
  rang C[j-1] à C[j] (exclu) ont même profile, et sur lequel se base
  NextPermutation().

  Sur le même principe, on pourrait imaginer un profile plus complexe,
  comme suit: à chaque distance i et sommet u, on calcule le graphe
  G[u][i] induit par les sommets à distance i de u. On peut alors
  calculer le profile de chaque sommet de G[u][i] et ordonner les
  sommets selon celui-ci.
*/
{
  if(H) H->int1=0; // par défaut, 0 tests
  if((G==NULL)||(H==NULL)) return NULL;
  if(G->n!=H->n) return NULL;

  int *P; // isomorphisme final
  int const n=G->n;

  if(G==H){ // isomorphisme trivial si même emplacement mémoire
    ALLOCZ(P,n,_i);
    return P;
  }
  if(G->n==0){ // cas de graphe nul traité à part pour éviter un plantage
    ALLOC(P,1); // on renvoie un élément car sinon on renverra NULL !
    return P;
  }

  param_bfs *param=new_param_bfs(); // pour le BFS
  int **profile,**profileG=NULL,**profileH;
  int *R,*C; // permutation et contraintes (sur les rangs)
  int u,v,t,r,i;
  graph* M;

  for(M=G;;){ // on fait la même chose pour M=G puis M=H
    ALLOC(profile,n); // profile[u]
    for(u=0;u<n;u++){ // faire un BFS pour tous les sommets u
      bfs(M,u,param); // le premier BFS va allouer param->D et param->P
      t=3+param->radius; // taille du tableau profile[u]
      ALLOC0(profile[u],t); // initialise le profile
      for(v=0;v<n;v++){
        i=param->D[v];
        if(i>0) profile[u][i+2]++; // compte les sommets à distance i>0 de v
        param->D[v]=-1; // réinitialise les distances pour les BFS suivants
      }
      profile[u][0]=t; // taille du profil
      profile[u][1]=u; // nom du sommet, pour qsort()
      profile[u][2]=param->cycle; // maille
    }
    QSORT(profile,n,fcmp_profile); // trie les profiles

    if(M==H){ profileH=profile; break; } // on s'arrête si M=H
    profileG=profile; // on refait la boucle pour H
    M=H;
  }
  free_param_bfs(param);

  // on verifie que profileG "=" profileH
  for(u=0;u<n;u++)
    if(fcmp_profile(profileG+u,profileH+u)){
      P=NULL;
      goto fin_noniso;
    }

  // calcule les contraintes
  // ici les profiles de G et H sont identiques
  ALLOC(C,n);
  R=profile[0]; // R=profile du premier sommet. NB: profile=profileH.
  for(u=t=0;u<n;u++){
    if(fcmp_profile(&R,profile+u)){ // si profiles différent
      R=profile[u];
      C[t++]=u;
    }
  }
  C[t]=n;

  ALLOC(P,n);
  ALLOCZ(R,n,_i); // initialise l'isomorphisme sur les rangs des profiles
  if(!H->sort) SortGraph(H); // on trie H pour la recherche dichotomique
  H->int1=0; // compte le nb de tests

  // vérifie, pour chaque permutation P, que P(G)=H
  do{
    H->int1++;

    // calcule P en fonction de R
    for(r=0;r<n;r++) P[profileG[r][1]]=profileH[R[r]][1];
    for(r=0;r<n;r++){ // on commence par les profiles longs: r=0,1,2, ...
      u=profileG[r][1]; // v=P[u] est le sommet correspondant à u dans H
      for(i=0,t=G->d[u];i<t;++i) // on regarde si chaque voisin de u est dans H->L[v]
        if(BSEARCH(P+(G->L[u][i]),H->L[P[u]],t,fcmp_int)==NULL){
          // alors élément non trouvé
          i=t;r=n; // prochaine permutation à tester
        }
    } // ici r=n (trouvé) ou n+1 (pas encore trouvé)
    if(r==n) goto fin_iso; // on a trouvé un isomorphisme P
  }
  while(NextPermutation(R,n,C));

  // si on arrive ici, c'est qu'on n'a pas trouvé l'isomorphisme
  free(P);
  P=NULL;

 fin_iso:
  free(R);
  free(C);

 fin_noniso:
  FREE2(profileG,n);
  FREE2(profileH,n);

  return P;
}


graph* Subgraph(graph* G, graph* H)
/*
  Détermine si G est un sous-graphe de H dans le cas où ils ont le même
  nombre de sommets. On renvoie un sous-graphe S de H isomorphe à G,
  et on renvoie NULL si H ne possède pas G comme sous-graphe ou si G
  et H n'ont pas le même nombre de sommets.

  Effets de bord:
  - les listes de G sont triées et donc G->sort vrai,
  - H->int1 contient le nombre total de tests effectués,
  - S->pint1 contient l'isomorphisme de S vers G, et donc de H vers G.

  L'algorithme est le suivant : on teste d'abord si la séquence des
  degrés de H est bien supérieure à celle de G (ceci prend un temps
  O(n)). Si c'est le cas, on effectue, pour tous les sous-graphes S de
  H qui ont autant d'arêtes que G, un test d'isomorphisme entre S et G
  grâce à isomorphisme(S,G).
*/
{
  int const n=H->n;
  H->int1=0; // nb de tests = 0 par défaut
  if(n!=G->n) return NULL; // pas le même nombre de sommets

  // on trie en O(n) les deux listes
  int dz=0; // taille pour les degrés : un de plus que le degré maximum
  for(int i=0;i<n;++i) dz=max(max(dz,G->d[i]+1),H->d[i]+1);
  NALLOC0(int,F,dz);
  int* const Eh=SortInt(H->d,NULL,n,0,&dz,F,SORT_INC);
  int* const Eg=SortInt(G->d,NULL,n,0,&dz,F,SORT_INC);
  free(F);
  int i;

  // on s'arrête si, pour un rang i donné, degH(i)<degG(i)
  for(i=0;i<n;++i) if(Eh[i]<Eg[i]) break;
  free(Eh);
  free(Eg);
  if(i<n) return NULL; // G ne peut pas être un sous-graphe de H

  int mg=CountEdges(G);
  int mh=CountEdges(H);
  graph* S=new_subgraph(H); // S=sous-graphe de H, alloue S->L et dimensionne S->d
  couple* const E=Graph2Edges(H); // liste des arêtes de H: e_j=(u,v) -> E[j].u=u et E[j].v=v
  int *B; // les arêtes de S, sous-ensemble d'indices d'arêtes de H
  int *P; // isomorphisme S->G
  int u,v,j,d;

  // initialise le sous-ensemble d'arêtes B de H avec mg arêtes
  ALLOC(B,mg);
  NextSet(B,-1,mg);
  d=0; // d=compteur pour le nombre total de tests

  do{
    // remplit S avec les arêtes de B
    DegreesZero(S); // position libre pour le sommet u de S
    for(i=0;i<mg;++i){ j=B[i]; // j=numéro de la i-ème arête de B
      u=E[j].i; v=E[j].j; // l'arête j de E est (u,v)
      AddEdge(S,u,v); // ajoute l'arête u,v
    }

    /* il vaut mieux que G soit le 2e paramètre, car il va être trié
       la première fois par Isomorphism(), puis plus jamais grâce au
       test de G->sort, alors que S serait trié à chaque appel */
    P=Isomorphism(S,G);
    d += 1+G->int1; // on ajoute 1 pour donner le nombre d'ensembles testés
  }while((P==NULL)&&(NextSet(B,mh,mg)));

  H->int1=d; // nombre total de tests

  if(P==NULL){ // on n'a pas trouvé de sous-graphe de H isomorphe à G
    free_graph(S);
    S=NULL;
  }
  else S->pint1=P; // S isomorphe à G, sous-graphe de H

  free(E);
  free(B);
  return S;
}


int *Minor(graph* H, graph* G)
/*
  Détermine si H est un mineur de G. Si c'est le cas, un tableau T est
  renvoyé, sinon NULL est renvoyé. Le tableau T code un modèle du
  mineur de H dans G. Plus précisément, T[u]=c, où u est un sommet de
  G, est le nom du sommet c de H si bien que l'ensemble des sommets u
  de G tel que T[u]=c forme le super-noeud c.

  L'algorithme est le suivant: on effectue, pour tous les ensembles de
  contractions d'arêtes de G produisant un mineur avec autant de
  sommets que H, un test de sous-graphe grâce à Subgraph().
*/
{
  graph* C; // graphe des couleurs = graphe contracté
  graph* S=NULL; // sous-graphe éventuellement isomorphe à C
  int *B; // sous-ensemble (d'indices) d'arêtes de G à contracter
  int *couleur; // les sommets de même couleurs seront contractés
  int *rang; // pour union-find rapide
  couple e;

  int nh=H->n;
  int ng=G->n;
  int c=ng-nh; // c=nb de contractions à effectuer
  int t;
  H->int1=t=0; // initialise le nb de tests
  if(c<0) return NULL; // pas de mineur

  couple *E=Graph2Edges(G); // E=liste des arêtes de G, met à jour G->m
  int mg=G->m;
  if(c>mg){ // fini s'il faut contracter plus d'arêtes qu'il y a dans G
    free(E);
    return NULL;
  }

  int i,u,v,x,y;
  int test=((c<<1)<ng); // vrai ssi on liste suivant les arêtes ou suivant les sommets
  ALLOC(B,c); NextSet(B,-1,c); // B=premier sous-ensemble de c arêtes de E
  ALLOC(couleur,ng); // couleur des sommets
  ALLOC(rang,ng); // rang des sommets, sert pour UNION-FIND

  /*
    On pourrait générer des sous-ensembles acycliques d'arêtes
    directement, en combinant NextSet() et le test d'acyclicité.
   */

  do{

    t++; // on compte 1 test par ensemble B testés

    // initialise la couleur et le rang des sommets
    for(u=0;u<ng;u++){ couleur[u]=u; rang[u]=0; }

    // on teste rapidement (avec UNION-FIND) si B contient un cycle
    for(i=0;i<c;++i){ e=E[B[i]]; // e=i-ème arête de B
      u=e.i; x=UF_Find(u,couleur);
      v=e.j; y=UF_Find(v,couleur);
      if(x==y) break; // il y a un cycle, sinon on fait UNION
      UF_Union(x,y,couleur,rang);
    }

    if(i==c){ // si B est acyclique, on fait un test de sous-graphe
      if(test)
        /* on met à jour la couleur de chaque sommet. Suivant les
           valeurs respectives de c et ng (test) on met à jour soit
           suivant les arêtes ou suivant les sommets. */
        for(i=0;i<c;++i){
          e=E[B[i]]; // e=i-ème arête de B
          UF_Find(e.i,couleur); // couleur[u]=UF_Find(u,...)
          UF_Find(e.j,couleur); // couleur[v]=UF_Find(v,...)
        }
      else
        for(u=0;u<ng;u++) UF_Find(u,couleur);

      // on recadre les couleurs dans [0,c[. Complexité: 4ng
      for(i=0;i<ng;rang[i++]=0);
      for(i=0;i<ng;++i) rang[couleur[i]]++; // rang=fréquence
      for(i=u=0;i<ng;++i) // repère les couleurs manquantes
        if(rang[i]==0) u++; else rang[i]=u;
      // ici rang[i]=nb de zéros (=valeurs manquantes) dans rang[0..i[
      for(i=0;i<ng;++i) couleur[i] -= rang[couleur[i]];

      C=GraphOfColor(G,couleur,nh);
      S=Subgraph(H,C); // avant l'appel, S=NULL nécessairement
      t += C->int1;
      free_graph(C); // on n'a plus besoin du graphe des couleurs
    }

  }while((S==NULL)&&(NextSet(B,mg,c)));

  H->int1=t;
  free(B);
  free(E);

  // on n'a rien trouvé
  if(S==NULL){
    free(couleur);
    free(rang);
    return NULL;
  }

  // on a trouvé un mineur, on construit le modèle dans rang[]
  for(u=0;u<ng;u++) rang[u]=S->pint1[couleur[u]];
  free_graph(S);
  free(couleur);
  return rang;
}


int *InducedSubgraph(graph* H, graph* G)
/*
  Indique si H est un sous-graphe induit de G. La fonction renvoie un
  ensemble X de sommets tel que G[X] est ismomorphe à H. Évidemment
  |X|=H->n. On renvoie dans G->int1 le nombre de tests effectués, et
  dans G->pint1 l'isomorphisme entre H et G[X].

  L'algorithme consiste à générer tous les ensembles X possibles de
  |V(H)| sommets et à tester l'isomorphisme entre G[X] et H.
 */
{
  if((G==NULL)||(H==NULL)) return NULL;
  int ng=G->n,nh=H->n;
  if(nh>ng) return NULL;

  graph* S;
  int *P,t=0;
  NALLOC(int,X,nh);
  NextSet(X,-1,nh); // premier sous-ensemble

  do{
    t++;
    S=ExtractSubgraph(G,X,nh,0);
    P=Isomorphism(S,H);
    t += H->int1;
    free_graph(S);
  }while((P==NULL)&&(NextSet(X,ng,nh)));

  G->int1=t;
  free(G->pint1); // pour éviter les fuites mémoires
  G->pint1=P;
  if(P==NULL){ free(X); X=NULL; }
  return X;
}


int GraphArcsFromTo(graph const * G, int u, int v)
/*
  Renvoie le nombre d'occurrences du sommet v au sein de la liste des
  voisins de u. Si les listes du graphe G sont triées (G->sort est
  vrai), une dichotomie est effectuée (donc en log(d(u))), sinon c'est
  un parcours séquentiel (en d(u)).

  Le nom GraphArcsFromTo est historique, datant d'avant la prise en charge
  des multigraphes.
*/
{
  if (G->sort) { // graphe trié : recherche dichotomique
    int * p = BSEARCH(&v, G->L[u], G->d[u], fcmp_int);
    if (p == NULL) {
      return 0;
    }
    int a = 1;
    int const * endOfL = G->L[u] + G->d[u];
    for (int * p2 = p + 1; p2 < endOfL && *p2 == v; ++p2) {
      ++a;
    }
    while (p > G->L[u] && *(p - 1) == v) {
      ++a;
      --p; // attention : si p < G->L[u], il n'est pas standard de le comparer à G->L[u] !
    }
    return a;
  }

  // sinon, recherche séquentielle
  int a = 0;
  for (int k = 0; k < G->d[u]; ++k) {
    if (G->L[u][k] == v) {
      ++a; // on a trouvé v dans la liste de u
    }
  }
  return a;
}


bool GraphIsSimple(graph const * G)
/*
  Indique si G est un graphe simple, c'est-à-dire n'a ni boucle ni
  arête multiple. Complexité : O(n+m).
*/
{
  NALLOC0(bits_t, neighb, bitnslots(G->n));
  for (int i = 0; i < G->n; ++i) {
    for (int a = 0; a < G->d[i]; ++a) {
      int j = G->L[i][a];
      if (i == j || bit(neighb, j)) {
        free(neighb);
        return false;
      } else {
        bit_on(neighb, j);
      }
    }
    for (int a = 0; a < G->d[i]; ++a) {
      bit_off(neighb, G->L[i][a]);
    }
  }
  free(neighb);
  return true;
}


bool IsClique(graph const * G, int subVLen, int subV[restrict subVLen])
/*
  Indique si les nœuds de subV forment une clique dans G. Les arêtes
  doivent être symétriques. Le tableau markers doit être de taille
  bitnslots(G->n). Il est demandé en paramètre pour diminuer la
  complexité d'un appel à IsClique() ; son contenu est remis à zéro à la
  fin de l'algorithme.

  Technique : dans le tableau de bits markers, on met à 1 le bit
  correspondant à chaque sommet de subV. Puis pour chaque sommet de
  subV : on met à 0 les bits correspondant à ce sommet et chacun de ses
  voisins, puis on vérifie s'il reste un bit à 1 dans subV. Si oui, on
  renvoie faux, sinon on réactive les bits pour le sommet suivant.
  Complexité en temps : O(|subV| + |subE|) où subE est l'ensemble des
  arcs du sous-graphe induit par subV. Pour avoir une clique, il faut
  |subE|=|subV|×(|subV|-1).
*/
{
  bool result = true;
  NALLOC(bits_t, markers, bitnslots(G->n));
  for (int vNum = 0; vNum < subVLen; ++vNum) {
    bit_on(markers, subV[vNum]);
  }
  for (int vNum = 0; vNum < subVLen; ++vNum) {
    int v = subV[vNum], deg = G->d[v];
    bit_off(markers, v);
    for (int adjNum = 0; adjNum < deg; ++adjNum) {
      bit_off(markers, G->L[v][adjNum]);
    }
    for (int vNum2 = 0; vNum2 < subVLen; ++vNum2) {
      if (bit(markers, subV[vNum2])) {
        result = false;
        goto done;
      }
      bit_on(markers, subV[vNum2]);
    }
  }
done:
  free(markers);
  return result;
}


bool IsReversedEliminationOrder(const graph * G, int * order)
/*
  Indique si l'ordre fourni est, pour le graphe G, un ordre
  d'élimination inversé (c'est-à-dire à parcourir depuis la fin). Cet
  ordre est retourné par LexBFS pour les graphes cordaux, qui peuvent
  donc être identifiés par l'association de ces deux fonctions.

  Un ordre d'élimination est un ordre tel que, pour chaque sommet, tous
  ses voisins qui se situent après dans l'ordre forment une clique.
  L'algorithme est en O(n+m).
*/
{
  NALLOC0(bits_t, neighbs, bitnslots(G->n));
  NALLOC(int, precNeighbs, G->n);
  bool result = true;
  for (int i = G->n - 1; i >= 0; --i) {
    int v = order[i];
    for (int a = 0; a < G->d[v]; ++a) {
      bit_on(neighbs, G->L[v][a]);
    }
    int nbPrecNeighbs = 0;
    for (int j = i - 1; j >= 0; --j) {
      int u = order[j];
      if (bit(neighbs, u)) {
        precNeighbs[nbPrecNeighbs] = u;
        ++nbPrecNeighbs;
      }
    }
    if (!IsClique(G, nbPrecNeighbs, precNeighbs)) {
      result = false;
      goto done;
    }
    for (int a = 0; a < G->d[v]; ++a) {
      bit_off(neighbs, G->L[v][a]);
    }
  }
done:
  free(neighbs);
  free(precNeighbs);
  return result;
}
