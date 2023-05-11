/* -*- coding: utf-8 -*

   Graph Generator   © Cyril Gavoille

*/


#include "util.h"
#include "settings.h"
#include "range.h"
#include "query.h"
#include "color.h"
#include "graph_adjacency.h"
#include "path_finding.h"
#include "graph_predicates.h"
#include "routing_schemes.h"


/* variables globales */

settings SETT = {
    .VERTEX0 = -1,
    .NORM = NORM_L2,
    .NORM_poly = 3,
    .FORMAT = F_standard,
    .WIDTH = 12,
    .DOTFILTER = "neato",

    .BOXX = -1,
    .XMAX = 1, .YMAX = 1,
    .ROUND = DBL_DIG, /* DBL_DIG (=15) est considérée comme valeur impossible pour ROUND et signifie aucun arrondi */
    .XYnoiser = -1,
    .XYtype = XY_UNIF,
    .XYratio = 1,
    .XYvsize = 1,
    .HASH = H_PRIME,
  };

void* CPARAM=NULL; /* liste de paramètres (pointeur tout type, en octets) pour -check */
void* FPARAM=NULL; /* liste de paramètres (pointeur tout type, en octets) pour -filter */
int CVALUE;      /* sert pour la valeur dans -filter */

struct{ /* pour définir une arête avec Out(i,j) sous le format F_userdot */
  adjacence *adj; // nom de la fonction d'adjacence
  int i,j;        // dernière arête calculée par adj(i,j)
  void *ptr;      // informations permettant d'afficher le dessin de l'arête i-j
} USERDOT;


void RemoveVertex(graph* const G,int const u){
/*
  Supprime toutes les occurences du sommet u dans le graphe G non
  null, sans renuméroter les sommets et sans réallouées les
  listes. Après cet appel, les listes de G ne sont plus forcément
  triées, mais la liste de G->L[u] existe toujours. Simplement G->d[u]
  est à zéro.

  Effet de bord: modifie G->sort, G->d[.], G->L[.].
  Attention ! G->n n'est pas modifié.
*/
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
  G->sort=0;
  return;
}


int AdjGraph(graph const* G,int u, int v){
/*
  Renvoie 1 ssi dans le graphe G le sommet v apparaît dans la liste
  d'adjacence de u. Si les listes du graphe G sont triées (G->sort est
  vrai), une dichotomie est effectuée (donc en log(deg(u))) sinon
  c'est un parcours séquentiel (en deg(u)).
*/

  /* recherche dichotomique si le graphe est trié */
  if(G->sort)
    return (bsearch(&v,G->L[u],G->d[u],sizeof(int),fcmp_int)!=NULL);

  /* sinon, recherche séquentielle */
  int i;
  for(i=G->d[u];i>0;)
    if(G->L[u][--i]==v) return 1; /* on a trouvé v dans la liste de u */
  return 0;
}


int Treewidth(graph* H, int code)
/*
  Calcul approché ou excat de la treewidth de H. Si code=0, on
  calcule une borne supérieure (heuristique degmin). Si code=1 on
  calcule la valeur exacte. H n'est pas modifié. Dans H->int1 on
  renvoie le nb de tests effectués.
*/
{
  if(H==NULL) return 0;
  int n,j,t,tw,l,v,n1;
  int d,r,i,u,k;
  int d0,r0,i0,u0;
  graph* G;

  H->int1=0;
  n=H->n;
  n1=n-1;
  tw=(code==1)? Treewidth(H,0) : min(n1,nb_edges(H));

  /* tw=upper bound sur tw. On a intérêt d'avoir la valeur la plus
     faible possible, car on va alors éliminer les mauvais ordres
     d'éliminations plus rapidement.

    tw max en fonction du nb m d'arêtes:
    m=0 => tw=0
    m=1 => tw=1
    m=2 => tw=1
    m=3 => tw<=2
    m=4 => tw<=2
    m=5 => tw<=2?
    m=6 => tw<=3
    ...
   */

  NALLOCZ(int,P,n,_i); /* permutation initiales des sommets */
  NALLOCZ(int,D,n,n1);

  do{
    G=GraphCopy(H); /* on copie H */
    GraphRealloc(G,D); /* plonge G dans le graphe complet */
    k=0; /* tw par défaut si G sans d'arêtes */

    for(j=0;j<n1;j++){ /* n-1 fois */

      H->int1++;
      u0=P[i0=j];
      d0=r0=G->d[u0];
      if(code==0){
        for(i=j;i<n1;i++){
          u=P[i]; d=G->d[u];
          if(d<=d0){
            /* calcule r=nb d'arêtes dans N(u) */
            for(r=l=0;l<d;l++)
              for(t=l+1;t<d;t++)
                r += AdjGraph(G,G->L[u][l],G->L[u][t]);
            if((d<d0)||(r<r0)){ d0=d;r0=r;i0=i;u0=u; }
          }
        } /* fin for(i=...) */
        P[i0]=P[j]; /* décale P[i], que si code=0 */
      }
      k=max(k,d0); /* met à jour tw */
      if(k>=tw) goto nextP; /* on ne fera pas moins */
      RemoveVertex(G,u0); /* supprime u */
      /* remplace N(u) par une clique */
      for(i=0;i<d0;i++){
        u=G->L[u0][i];
        for(t=i+1;t<d0;t++){
          v=G->L[u0][t];
          if(!AdjGraph(G,u,v)) ADD_EDGE(G,u,v);
        }
      }

    } /* fin for(j=...) */

    tw=min(tw,k);
  nextP:
    free_graph(G);
    if((code==0)||(tw<2)) break; /* si tw(G)=0 ou 1, alors on ne
                                    trouvera pas plus petit */
  }while(NextPermutation(P,n,NULL));

  free(D);
  free(P);
  return tw;
}


int *Prune(const graph* G,int *z,int code)
/*
  Renvoie un ordre d'élimination des sommets par degré minimum. Le
  résultat est un tableau T de taille G->n de sorte que u=T[i] est un
  sommet de degré minimum du graphe G_i défini par:

           G_i := G \ { T[0] ∪ ... ∪ T[i-1] }

  Le graphe G n'est pas modifié. La complexité est linéaire,
  i.e. O(n+m). Si *z<>NULL, on retourne dans z une valeur dépendante
  de code, comme ceci:

  - Si code=0, alors en retour, z vaut le degré maximum rencontré,
    soit la dégénérescence du graphe, ou encore la valeur max_i
    deg_{G_i}(T[i]).

  - Si code=1, alors en entrée z vaut un seuil si bien que seuls les
    sommets u de degré <= z sont placés dans T, et le processus
    s'arrête. Au retour z vaut le nombre de sommets placés
    correctement dans T. Si *z=NULL, alors on ne fait rien et on
    renvoie NULL. On peut ainsi facilement supprimer tous les sommets
    isolés d'un graphe, voir CHECK_PRUNE.
*/
{
  int i,j,u,v,d,k,p,r,t,c;
  int const n=G->n;
  int const n1=n-1;

  /*
    1. On construit les tableaux suivants:

    T[0..n[ = tableau de sommets supprimés par degré minimum (le résultat)
    R[0..n[ = tableau de positions dans T des sommets (T[i]=u <=> R[u]=i)
    D[0..n[ = tableau des degrés des sommets (D[u]=deg dans G_i)
    P[0..n[ = tableau des positions dans T du premier sommet de degré donné

    2. On traite les sommets dans l'ordre T[0], T[1], ... Supposons
    que u = T[i]. Alors, pour chaque voisin v dans G, encore existant
    (donc situé après i dans le tableau T), on met à jour les tables
    T,R,D,P mais sans modifier G.
  */

  if(n<1) return NULL; // rien à faire dans ce cas
  if(code==1 && z==NULL) return NULL; // rien à faire

  /* initialise T,R,D,P en temps O(n) */
  NALLOCZ(int,D,n,G->d[_i]);
  int *R=SortInt(D,NULL,n,0,NULL,SORT_INDEXe);
  NALLOC(int,T,n); for(u=0;u<n;u++) T[R[u]]=u;
  NALLOCZ(int,P,n,-1);
  for(i=n1;i>=0;i--) P[D[T[i]]]=i; // i=n-1,...,0
  c=0; if(code==1) c=*z; // c=0 par défaut sauf si code=1

  /* parcourt G en temps O(n+m) */
  for(i=0;i<n1;i++){ // pour chaque sommet, pas besoin de faire le dernier
    u=T[i]; // u = sommet de degré (D[u]) minimum
    if(D[u]>c){
      if(code==0) c=D[u]; // mémorise le plus grand degré rencontré
      else if(code==1) break;  // deg min trop grand, on sort
    }
    d=G->d[u]; // d = deg(u)
    for(j=0;j<d;j++){ // pour chaque voisin
      v=G->L[u][j]; // v=voisin de u
      r=R[v]; // v=T[r]
      if(r>i){ // mettre à jour que si v existe encore
        k=D[v]--; // le degré de v diminue, k=D[v] juste avant
        p=P[k--]++; // on va échanger v et T[p]. Les sommets de degré k commencent juste après
        if(P[k]<0) P[k]=p; // y'a un sommet de degré k en plus
        if(p>i){  // si p est avant i, ne rien faire. Cel arrive que si k=0
          t=T[p]; // t = 1er sommet de de degré k
          T[p]=v; // dans T, on avance v en position p (à la place de t donc)
          T[r]=t; // on met t à la place de v
          R[v]=p; // on met à jour la nouvelle position de v dans T
          R[t]=r; // on met à jour la nouvelle position de t dans T
        }
      }
    }
  }

  if(z && code==0) *z=c; // renvoie la dégénérescence
  if(z && code==1){
    if(i==n1 && c>=0) i++; // gère le dernier sommet
    *z=i; // renvoie le nombre de valeurs dans T
  }

  free(R);
  free(D);
  free(P);
  return T;
}


int *GreedyColor(graph* const G,int* const R)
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
  int i,j,u,d,l,c;
  int const n=G->n;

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

  for(;i>=0;i--){ /* en partant de la fin */
    u=(R==NULL)? i : R[i];
    d=G->d[u]; /* d = deg(u) */

    /* on liste dans L et M les couleurs rencontrées */
    for(j=l=0;j<d;j++){ /* pour chaque voisin v de u */
      c=C[G->L[u][j]]; /* c=couleur du voisin v */
      if(c>=0){ /* voisin déjà colorié ? */
        L[l++]=c; /* on ajoute la couleur c à la liste */
        M[c]=1; /* la couleur c n'est pas à prendre */
      }
    }

    /* on cherche la 1ère couleur à 1 (=non-rencontrée) */
    j=0; while(M[j]) j++; /* s'arrête toujours à cause de la sentiennelle */
    C[u]=j; /* j est la couleur recherchée pour u */
    G->int1=max(G->int1,j); /* couleur maximum rencontrée */

    /* il faut ré-initialiser rapidement M */
    for(j=0;j<l;j++) M[L[j]]=0; /* on efface les 1 qu'on à mis dans M */
  }

  free(L);
  free(M);
  return C;
}


void HalfGraph(graph* const G,int const code){
/*
  Transforme G en un graphe asymétrique (avec G->sym=1) en graphe
  symétrique en ne gardant que les arcs u->v tels que v<u si code=0 ou
  bien tels que u<v si code=1. En particulier les boucles sont
  supprimés. Les listes d'adjacence sont aussi triées par ordre
  croissant et les tables raccourcies (realloc). Cela permet de faire
  des parcours de graphe deux fois plus rapidement, par exemple, pour
  vérifier qu'une coloration est propre. Le champs ->sym est mis à
  jour. L'exécution est plus rapide si code=0.
*/
  if(G==NULL) return;
  if(!G->sym) return;

  int const n=G->n;
  int i,u,d;
  NALLOC(int,D,n); // tableau des nouveaux degrés

  SortGraph(G,0); // tri par ordre croissant les listes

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
  G->sym=0; // G est désormais asymétrique
  return;
}


void kColorSat(graph* const G,int const k){
/*
  Affiche les contraintes SAT pour la k-coloration de G au format
  Dimacs. Attention ! G est modifié (manque la moitié de ses arcs).

  Le nombre de variables est n*k.
  Le nombre de clause est n+m*k.
*/

  if(G==NULL) return;
  int const n=G->n;
  int const m=nb_edges(G);
  int c,u,i,d;

  printf("p cnf %i %i\n",n*k,n+m*k);

  /*
    Variables: chaque sommet i a k variables numérotés x(i,c) avec
    i=0..n-1 et c=0..k-1. Il faut x(i,c)>0. On pose x(i,c)=1+k*i+c.

    Contraintes sommets: il faut x(i,0) v ... v x(i,k-1), et la
    conjonction pour tous les sommets.

    Containtes arêtes: pour chaque arête {i,j} et couleur c il ne faut
    pas que x(i,c)=x(j,c). Autrement dit il faut -x(i,c) v -x(j,c). Il
    faut la conjonction de toutes les couleurs c et toutes les arêtes
    {i,j}.
  */

  /* liste chaque sommet */
  for(u=0;u<n;u++){
    for(c=0;c<k;c++) printf("%i ",1+u*k+c);
    printf("0\n");
  }

  HalfGraph(G,0); /* enlève la moitié des arcs */

  /* liste chaque arc */
  for(u=0;u<n;u++){
    d=G->d[u];
    for(i=0;i<d;i++)
      for(c=0;c<k;c++)
        printf("-%i -%i 0\n",1+u*k+c,1+G->L[u][i]*k+c);
  }

  return;
}


void kIndepSat(graph* const G,int const k){
/*
  Affiche les contraintes SAT au format Dimacs pour ensemble
  indépendant de taille k pour le graphe G. Attention ! G est modifié
  (manque la moitié de ses arcs).

  Variables:

    Pour chaque i=0..n-1:
    X(i)=1 ssi le sommet i est dans l'ensemble indépendant.
    Si i-j est une arête alors -X(i) v -X(j).
    NB: pour Vertex Cover, il faudrait suffit d'ajouter X(i) v X(j).

    Pour chaque t=0..n et b=0..k:
    Y(t,b)=1 ssi la somme des t variables X_0+...+X(t-1) est au
    moins b. On a:

       Y(n,k) = 1
       Y(t,0)=1 pour tout t>=0
       Y(t,b)=0 pour tout 0<=t<b et b>0
       Y(t,b) => Y(t-1,b) v (Y(t-1,b-1) ^ X(t-1))

       <=> -Y(t,b) v Y(t-1,b) v Y(t-1,b-1) ET
           -Y(t,b) v Y(t-1,b) v X(t-1)

    #variables X(i): n
    #variables Y(t,b): (n+1)*(k+1)
    #variables totales: n+(n+1)*(k+1)

*/

  if(G==NULL) return;

  int const n=G->n;
  int const m=nb_edges(G);
  int i,j,t,d,b;

  // il faut entrer le nombre exactes de variables et de clauses
  printf("p cnf %i %i\n",n+(n+1)*(k+1),m+n+2+k*(k+1)/2+k*(2*n+1-k));

  /* numéros des variables: attention de ne surtout pas utiliser la
     variable numéro 0 qui signifie "fin de ligne" */

#define X(i)   ((i)+1)             // numéro de la variable X(i)
#define Y(t,b) (n+1+(t)*(k+1)+(b)) // numéro de la variable Y(t,b)

  HalfGraph(G,0); /* rend le graphe simple et asymétrique */

  // pour chaque arêtes i-j: -X(i) v -X(j)
  // #clauses: m
  for(i=0;i<n;i++){
    d=G->d[i];
    for(j=0;j<d;j++)
      printf("-%i -%i 0\n",X(i),X(G->L[i][j]));
  }

  // Y(n,k)=1
  // #clause: 1
  printf("%i 0\n",Y(n,k));

  // cas b=0 et t>=0: Y(t,0)=1
  // #clauses: n+1
  for(t=0;t<=n;t++) printf("%i 0\n",Y(t,0));

  // cas b>=1 et 0<=t<b: Y(t,b)=0
  // #clauses: 1+2+3+...+k = k*(k+1)/2
  for(b=1;b<=k;b++)
    for(t=0;t<b;t++)
      printf("-%i 0\n",Y(t,b));

  // cas b>=1 et t>=b: récurrence
  // #clauses: 2*∑_{b=1}^k (n-b+1) = 2*(n+1)*k - k(k+1) = k*(2*n+1-k)
  for(b=1;b<=k;b++)
    for(t=b;t<=n;t++){
      printf("-%i %i %i 0\n",Y(t,b),Y(t-1,b),Y(t-1,b-1));
      printf("-%i %i %i 0\n",Y(t,b),Y(t-1,b),X(t-1));
    }

#undef X
#undef Y
}


int* kColor(graph* const G,int const k){
/*
  Algorithme permettant de colorier en au plus k couleurs un graphe G,
  si c'est possible. La complexité est (n+m)*k^{n-1} dans le pire des
  cas. On renvoie un tableau C[0..n[ où C[u] est la couleur du sommet
  u, un entier entre 0 et k-1. On renvoie NULL s'il n'est pas possible
  de colorier G en k couleurs, si G=NULL ou k<1. On renvoie dans
  G->int1 la couleur maximum utilisée (qui peut être < k-1). On
  utilise toutes les couleurs de [0,G->int1]. On symétrise le graphe,
  qui est donc modifié, afin d'enlever la moitié des arêtes à
  vérifier.

  La stratégie est la suivante. On part d'une coloration initiale des
  sommets C=[0,...,0,k-1] où la couleur du dernier sommet u=n-1 est
  fixée par C[n-1]=k-1. Puis on vérifie si C est propre ou non. Si
  c'est non, on incrémente C comme un compteur, et on recommence avec
  la coloration suivante. Ainsi toutes les colorations possibles de G
  sont passées en revue. On teste toujours en priorité la dernière
  arête qui a posé problème avant de vérifier tout le graphe.

  Optimisations possibles à faire:

  1. Réduction de données. On peut supprimer récursivement les sommets
     de degré < k. On pourra toujours les ajouter à la fin si la
     coloration a réussie.

  2. On peut décomposer le graphe en composantes connexes, il y a
     ainsi moins de colorations possibles à tester.

  3. On peut renuméroter les sommets selon un parcours BFS. De cette
     façon la vérification pourrait être accélérée lorsqu'on change
     une seule couleur.

*/

  int c,i,d,u,v,b,*T;
  if((G==NULL)||(k<1)) return NULL;
  HalfGraph(G,0); /* enlève la moitié des arêtes */
  int const n=G->n;

  NALLOCZ(int,C,n,0); /* C[u]=couleur du sommet u */
  C[n-1]=k-1; /* on peut supposer que le sommet n-1 a une couleur fixée */
  if(n<2) goto fin_kcolor; /* s'il y a un seul sommet */
  b=1; /* b=vrai ssi la dernière arête coloriée est propre */

  do{
    /* vérifie si C est une coloration propre */
    if(b){ /* on le fait que si b est vrai */
      for(u=0;u<n;u++){ /* pour chaque sommet */
        c=C[u]; d=G->d[u]; /* degré et couleur de u */
        for(i=0;i<d;i++) /* pour chaque voisin de i */
          if(c==C[G->L[u][i]]) break; /* coloration pas propre */
        if(i<d) break; /* coloration pas propre */
      }
      if(u==n) goto fin_kcolor; /* la coloration est propre */
    }
    /* ici l'arête (u,i) n'est pas correctement coloriée */

    /* on change C en incrémentant le compteur */
    v=0;
  loop_kcolor:
    C[v]++;
    if(C[v]==k){
      C[v++]=0;
      if(v==n) break;
      goto loop_kcolor;
    }

    /* est-ce que l'arête (u,i) est toujours mal coloriée ?
       si oui, pas la peine de vérifier tout le graphe */
    b=(C[u]!=C[G->L[u][i]]); /* b=vrai ssi (u,i) est propre */

  }while(v<n);

  /* aucune coloration trouvée */
  free(C);
  return NULL;

 fin_kcolor:
  /* on a trouvé une coloration propre */
  /* on réduit l'espace des couleurs utilisées.  NB: ici on a encore
     C[n-1]=k-1 */

  ALLOCZ(T,k,-1);
  /* si T[c]=i, alors la couleur c se renumérote en i. Si c n'a jamais
     été rencontrée, alors i=-1 */

  for(i=u=0;u<n;u++){
    if(T[C[u]]<0) T[C[u]]=i++; /* la couleur C[u] n'a pas jamais été vue */
    C[u]=T[C[u]]; /* ici la couleur C[u] a déjà été vue */
  }

  free(T); /* plus besoin de T */
  G->int1=i-1; /* couleur max utilisée */
  return C;
}


int* power_law_seq(int n, double t, int *T){
/*
  Écrit dans le tableau T une distribution de degré pour un graphe à
  n>0 sommets selon une lois en puissance d'exposant t>0. On renvoie
  NULL si les paramètres n et t ne sont pas corrects. La distribution
  renvoyée dans T est codée par une suite (2k,n_1,d_1,...,n_k,d_k)
  contenant k paires (n_i,d_i) signifiant n_i sommets de degré d_i. La
  taille de T est donc T[0]+1 = 2k+1. Si T=NULL, alors T est alloué et
  renvoyé, sinon il doit être assez grand pour recevoir la
  distribution. La taille de T, sans jamais dépasser 2n+1, vaut en
  théorie |T| = O(n^{1/t}). En pratique on a:

    t    n     |T|        t    n     |T|        t    n     |T|
   ----------------      ----------------      ----------------
    2.0  10^3  50         2.5  10^3  28         3.0  10^3  18
    2.0  10^4  156        2.5  10^4  70         3.0  10^4  40
    2.0  10^5  494        2.5  10^5  176        3.0  10^5  86
    2.0  10^6  1560       2.5  10^6  446        3.0  10^6  188
    2.0  10^7  4932       2.5  10^7  1122       3.0  10^7  404
   ----------------      ----------------      ----------------

  La distribution est la suivante:
  - d_1=1, n_1 = ⌊exp(a)⌋ + n-s(a)
  - d_i=i, n_i = ⌊exp(a)/i^t⌋ pour i dans [2,p(a)]
  - a est un réel minimisant |n-s(a)| avec
    s(a) := ∑_{i=1}^{p(a)} ⌊exp(a)/i^t⌋
    p(a) := ⌊exp(a/t)⌋

  Attention ! Dans l'article original de [Lu01], il y a une erreur
  dans le signe du terme correctif r=n-s(a) pour les sommets de degré
  1. Il faut faire +r et non -r comme c'est écrit.

  Le nombre de paires (n_i,d_i) dans T est exactement p(a). Si n>0,
  alors T contient au moins 1 paire (et au plus n), car les d_i sont
  différents. On a s(0)=1 car p(0)=1. Aussi si a>=ln(n)+1, alors s(a)
  ≥ floor{exp(a)} ≥ n.

  En choisissant a0=0 et a1=ln(n)+1, on a alors s(a0) <= n <=
  s(a1). La fonction s(a) étant croissante, pour minimiser n-s(a) on
  réalise une recherche binaire pour a dans [a0,a1]. Le nombre
  d'itérations est au plus 64 (car sizeof(double)*8=64).
*/
  if((t<=0)||(n<=0)) return NULL;

  /* calcule la valeur de 'a' optimale */

  double a0=0,a1=log(n)+1.0; // intervalle pour a
  double a,b,e; // a=milieu de [a0,a1], b=meilleur a
  int p,i,j,s,cont=1; // cont=1 ssi on continue le calcul
  int r=0; // r=valeur minimum (=0 au départ)

  do{
    a=(a0<a1)? (a0+a1)/2 : a0; // si a0>=a1, on calcule s puis on s'arrête
    if((a==a0)||(a==a1)) cont=0; // intervalle trop faible, on calcule s puis on s'arrête
    e=exp(a); p=(int)exp(a/t); // p=nombre de paires, NB: p>=1
    for(s=0,i=1;i<=p;i++) s += (int)(e/pow(i,t)); // calcule s=s(a)
    if(s==n) cont=0; // valeur optimale, on va avoir b=a
    if((r==0)||(abs(n-s)<abs(r))) b=a,r=n-s; // NB: si s=n, alors b=a
    if(s<n) a0=a; // on est avant n
    if(s>n) a1=a; // on est après n
  }while(cont);

  /* ici on a calculé b, le meilleur a */

  e=exp(b);
  p=(int)exp(b/t); // nombre de paires
  if(T==NULL) ALLOC(T,2*p+1);
  T[0]=2*p; // taille du tableau

  /* écrit la distribution dans T */

  for(j=i=1;i<=p;i++){
    T[j++]=(int)(e/pow(i,t)); // NB: si i=1, T[1]=floor(exp(b))
    T[j++]=i;
  }
  DEBUG(PRINT(j););

  T[1]+=r; // correction pour les sommets de degré 1

  return T;
}


/***********************************

         ROUTINES POUR LES
       FONCTIONS D'ADJACENCE

***********************************/

// Pour avoir la liste de toutes les fonctions d'adjacence:
// grep '^int.*(query\* const Q)' gengraph.c

/* code souvent utilisé dans les fonctions d'adjacence */

#define TEST_n       do{ if(Q->n<1){ Q->n=0; return 0; }}while(0)
#define SET_n(X)     do{ Q->n=(X); TEST_n; }while(0)
#define RET_n(X)     do{ Q->n=(X); if(Q->n<1) Q->n=0; return 0; }while(0)
#define RET_a(X)     do{ Q->a=(X); return 0; }while(0)
#define RET_error(X) do{ Q->error=(X); return 1; }while(0)

/*
#include <boost/preprocessor/control/if.hpp>
#define RET_n(X)     BOOST_PP_IF(0,                                     \
                                 do{ return Q->n=0; }while(0),          \
                                 do{ Q->n=(X); if(Q->n<1) Q->n=0; return 0; }while(0) \
                                 )
*/

int free_pos(query* const Q)
/*
  Routine permettant de libérer les tableaux Q->xpos, SETT.XSEED, ...

  La fonction devrait toujours être exécutée dans une fonction
  d'adjacence avec Q->code=QUERY_END. Renvoie 0 si tout c'est bien
  passé, 1 sinon.
*/
{
  free(Q->xpos), free(Q->ypos);
  free(SETT.XSEED); free(SETT.YSEED);
  Q->xpos=Q->ypos=SETT.XSEED=SETT.YSEED=NULL;
  return 0;
}


int free_rep(query* const Q)
/*
  Routine permettant de libérer le tableau Q->rep. Renvoie 0 si tout
  c'est bien passé, 1 sinon.
*/
{
  free(Q->rep);
  Q->rep=NULL;
  Q->k=0;
  return 0;
}


int adjacency_rep(query* const Q)
/*
  Fonction d'adjacence entre Q->i et Q->j commune à beaucoup de
  graphes. Elle est basée sur une k-orientation, chaque sommet u ayant
  une liste d'au plus k voisins stockés dans Q->rep[u][0..k[ où
  k=|Q->k|. Cette k-orientation peut comprendre des boucles et des
  arcs symétriques.

  Le résultat, renvoyé dans Q->a, dépend de Q->directed: si le graphe
  est symétrique (Q->directed est faux), alors on fait un double
  test. La fonction modifie Q->a et renvoie toujours 0. On arrête le
  parcours de Q->rep[Q->i][t] que lorsque t=Q->k-1. Si Q->k<0, on
  arrête le parcours à la première valeur <0 rencontrée ou si
  t=|Q->k|-1.
*/
{
  int const b=(Q->k<0);
  int const k=abs(Q->k);
  int t;

  // cherche j dans rep[i]
  for(t=0;t<k;t++){
    if(Q->rep[Q->i][t]<0){ if(b) break; else continue; }
    if(Q->rep[Q->i][t]==Q->j) RET_a(1);
  }
  if(Q->directed) RET_a(0); // on s'arrête là si orienté

  // cherche i dans rep[j] si non orienté
  for(t=0;t<k;t++){
    if(Q->rep[Q->j][t]<0){ if(b) break; else continue; }
    if(Q->rep[Q->j][t]==Q->i) RET_a(1);
  }
  RET_a(0);
}


int graph_rep(query* const Q)
/*
  Construit Q->G d'après la représentation implicite Q->rep, comme
  utilisée dans adjacency_rep(Q). Renvoie 0 si tout c'est bien passé
  et 1 si Q->G existait déjà (non NULL). On recopie essentiellement
  Q->rep[u] dans Q->G->L[u] en sautant les valeurs <0 (père non
  existant).
*/
{
  int const b=(Q->k<0);  // vrai si mode "-1"
  int const k=abs(Q->k); // taille de Q->rep[u]
  int const n=Q->n;      // nombre de sommets
  int d,c,v;

  if(Q->G) return 1; // il y a déjà un graphe
  Q->G=new_graph(n);
  Q->G->sym=0; // les listes de G ne sont pas a priori symétrique

  for(int u=0;u<n;u++){ // pour chaque sommet

    // calcule le degré a priori de u
    if(b) for(d=0; d<k && Q->rep[u][d]>=0; d++);
    else d=Q->k;
    Q->G->d[u]=d;

    // alloue G->L[u]
    ALLOC(Q->G->L[u],d);

    c=0; // compte le degré sans les valeurs <0
    for(int j=0;j<d;j++){
      v=Q->rep[u][j]; // v=j-ième voisin
      if(v<0) continue; // saute les voisins <0
      else Q->G->L[u][c++]=v; // ajoute le voisin v
    }
    if(c<d){ // si rencontré des voisins <0, alors réduit la liste
      Q->G->d[u]=c; // mise à jour du degré
      REALLOC(Q->G->L[u],c); // réallocation
    }

    //PRINTT(Q->G->L[u],c);
  }
  //PrintGraph(Q->G);

  return 0;
}


/***********************************

         GRAPHES DE BASE

***********************************/

/*
  Une fonction d'adjacence de graphe, disons adj(Q), effectue un
  calcul en fonction de la requête Q->code et des divers paramètres
  contenus dans Q. Le code typique ressemble donc à un switch(Q->code)
  comme ci-dessous.

  int adj(query* const Q)
  {
    switch(Q->code){
    case QUERY_INIT: Q->n=...; return 0; // ou RET_n(...);
    case QUERY_ADJ:  Q->a=...; return 0; // ou RET_a(...);
    }
    return 1;
  }

  Toutes les fonctionalités ne sont pas forcément implémentées.
  Cependant, a minima, QUERY_INIT (pour déterminer Q->n) et QUERY_ADJ
  (pour déterminer Q->a) doivent être implémentées. La fonction doit
  renvoyer 0 si tout c'est bien passée, et 1 sinon. Dans ce cas, il
  est possible de renseigner Q->error. On s'aperçoit donc si une
  fonctionalité est codé en testant si le code retour est 0 ou 1.

  Rem1: Plutôt que d'utiliser "return 0" à la fin de chaque "case", on
  pourrait mettre un "break" puis un "return 0" en dehors du "switch"
  avec aussi un "default: return 1". Cependant un "return" direct est
  plus rapide, ce qui peut être important pour QUERY_ADJ et QUERY_NAME
  par exemple.

  Rem2: Attention aux subtilités de l'instruction "switch". Les
  différents "case" correspondent à des étiquettes comme un "goto". En
  particulier, les déclarations avec initialisation ne sont pas
  valides juste après un "case". Une solution est de déplacer (plus
  loin) la déclaration ou d'inserer une instruction (éventuellement
  vide ";") entre le "case" et la déclaration, ou encore de créer un
  block. Voici un résumé:

    (incorrect)        (correct)          (correct)           (correct)

  case QUERY_ADJ:    case QUERY_ADJ:    case QUERY_ADJ:;    case QUERY_ADJ:
    int k=42;          int k;             int k=42;           { int k=42;
    ...;               k=42;              ...;                  ...;
                       ...;                                     }

  Rem3: Il faut éviter de traiter l'erreur directement dans QUERY_INIT
  avec Erreur(...) car les fonctions peuvent s'appeler en cascade, et
  on peut ne plus comprendre d'où vient l'erreur. C'est à l'appelant
  de gérer l'erreur (en récupérant le code d'erreur et en prenant la
  décision qui s'impose. Dans la plupart des cas on peut se contenter
  de renvoyer le graphe vide avec RET_n(0) si les paramètres sont
  incorrects. Si l'on souhaite renvoyer une erreur particulière on
  peut (devrait) faire:

    case QUERY_INIT:
      ...;
      if(...) RET_error(42);
      ...;

  Les différentes fonctionnalités sont (pour Q->code):

    QUERY_INIT: détermine Q->n, initialise la fonction
    QUERY_END: termine la fonction
    QUERY_ADJ: détermine Q->a en fonction de Q->i, Q->j et des paramètres
    QUERY_NAME: détermine Q->name, le nom du sommet Q->i
    QUERY_GRAPH: construit le graphe Q->G

    [et à finaliser ...]

    QUERY_LIST: détermine la liste des voisins de Q->i
    QUERY_DOT: détermine le dessin d'une arête au format dot
    QUERY_DEG: détermine le degré du sommet Q->i
    QUERY_LNAME: pour la liste des noms des sommets

  Certaines fonctions d'adjacence supposent Q->i < Q->j. Cela signifie
  que le résultat peut ne pas être correct, voir produire une erreur
  grave, si l'option -directed est présente.

  C'est une mauvaise idée que d'utiliser des variables statiques dans
  les fonctions d'ajacence car elles peuvent s'appeler entre elles
  pour factoriser des codes qui sont proches. Si les pré-calculs sont
  les bienvenus dans QUERY_INIT pour optimiser QUERY_ADJ, il faut
  impérativement stocker leurs résultats dans les champs de la
  variable Q.

  On devrait systématiquement, lors de l'initialisation avec
  QUERY_INIT, avoir le test "if(Q->n<1){ Q->n=0; return 0; }" ou
  encore utiliser la macro "TEST_n;" (le cas "Q->n=0" dans le
  "if(Q->n<1)" est important) permettant de générer le graphe vide
  sans rien faire d'autre surtout pour les graphes allouant de la
  mémoire (Q->rep, Q->xpos, ...) et qui nécessitent que Q->n>0.

  Les graphes utilisant le tableau Q->rep[u] (représentation
  implicite) pour chaque sommet u devraient se terminer par la
  libération des tableaux comme ceci:

    case QUERY_END:
      return free_rep(Q);

  De même, les graphes géométriques qui utilisent les tableaux Q->xpos et
  Q->ypos devraient se terminer par leur libération comme ceci:

    case QUERY_END:
      return free_pos(Q);

  Et si la fonction utilise les types de tableaux:

    case QUERY_END:
      return free_rep(Q)||free_pos(Q);

  Pour les graphes géométriques, ce n'est pas la peine de définir
  QUERY_NAME. Les coordonnées des sommets pouvent être affichées par
  l'option -label -3.

  Pour les graphes supportant l'option -fast, on devrait ajouter:

  case QUERY_END:
      free_graph(Q->G); Q->G=NULL;
      ...;

*/


int load(query* const Q)
/*
  Graphe défini par un fichier (ou l'entrée standard). À
  l'initialisation, il est chargé en mémoire dans la variable Q->G de
  type "graph". Suivant la valeur de Q->G->sort, le test d'adjacence
  est linéaire ou logarithmique en min{deg(i),deg(j)}.
*/
{
  switch(Q->code){

  case QUERY_GRAPH:
    /* le graphe Q->G existe */
    return 0;

  case QUERY_END:
    free_graph(Q->G); Q->G=NULL;
    return 0;

  case QUERY_INIT:
    Q->G=File2Graph(Q->sparam,2); /* remplit Q->G à partir du fichier */
    if(Q->G->f>0){ /* si c'est une famille, on sélectionne le premier graphe */
      graph* G=GraphCopy(Q->G->G[0]); /* copie le premier graphe */
      free_graph(Q->G); /* libère complètement la famille Q->G */
      Q->G=G; /* Q->G=premier graphe */
    }
    if(!Q->G->sym) Q->directed=1; /* si le graphe est asymétrique */
    RET_n(Q->G->n);

  case QUERY_ADJ:
    /* pour avoir du min{deg(i),deg(j)} en non-orienté */
    if((!Q->directed)&&(Q->G->d[Q->i]>Q->G->d[Q->j])) Q->a=AdjGraph(Q->G,Q->j,Q->i);
    else Q->a=AdjGraph(Q->G,Q->i,Q->j);
    return 0;

  }

  return 1;
}


int prime(query* const Q)
{
  switch(Q->code){
  case QUERY_INIT: RET_n(Q->param[0]);
  case QUERY_ADJ: RET_a( (Q->i>0)&&(Q->j>1)&&((Q->i%Q->j)==0) );
  }
  return 1;
}


int paley(query* const Q)
/*
  Le résidu est r=|i-j|. Pour savoir si r est un carré, on teste s'il
  existe un entier k<=(n-1)/2 tel que (k*k)%n=r. Le nombre de carrés
  si dans Z/nZ, si n est premier vaut (n+1)/2.
*/
{
  int const n=Q->param[0];
  switch(Q->code){
  case QUERY_INIT: RET_n(n);
  case QUERY_ADJ:;
    int const q=n/2;
    int const r=abs(Q->i-Q->j);
    for(int k=1;k<=q;k++) if(r==((k*k)%n)) RET_a(1);
    RET_a(0);
  }
  return 1;
}


int comb(query* const Q)
/*
  Utilise i<j.
  On pourrait utiliser "grid 1 n -star -1".
*/
{
  int const n=Q->param[0];
  switch(Q->code){
  case QUERY_INIT: RET_n(2*n);
  case QUERY_ADJ: RET_a( ((Q->j<n)&&(Q->j==Q->i+1))||(Q->j==Q->i+n) );
  }
  return 1;
}


int sunlet(query* const Q)
/*
  Utilise i<j.
  On pourrait utiliser: "grid 1 -n -apex -1"
*/
{
  if((Q->code==QUERY_ADJ)&&(Q->i==0)&&(Q->j==Q->param[0]-1)) RET_a(1);
  return comb(Q);
}


/* types pour alkane() */
enum{
  ALK_NOR,
  ALK_CYC,
  ALK_ISO,
  ALK_NEO,
  ALK_SEC,
  ALK_TER,
};


int alkane(query* const Q)
/*
  Utilise i<j.

  Les sommets C ont des numéros < n.
  Les sommets H ont des numéros ≥ n.
  Pour les sommets C, dans l'ordre on trouve:
  - les sommets de degré 1
  - les sommets de degré 3
  - les sommets de degré 4
  - les sommets de degré 2
  Cette numérotation permet de gérer de manière uniforme et simple
  les adjacences C-H. Les adjacences C-C se font aux cas par cas.

  Q->wrap[0]: borne inférieure pour n
  Q->wrap[1]: nombre de sommets C de degré 1
  Q->wrap[2]: nombre de sommets C de degré 3
  Q->wrap[3]: nombre de sommets C de degré 4

  Vidéos sur le nom des alkanes:
  https://fr.khanacademy.org/science/organic-chemistry/
  bond-line-structures-alkanes-cycloalkanes#naming-alkanes
*/
{
  int const type=Q->param[0];
  int const n=Q->param[1]; // n=nombre d'atomes de C
  static int P_NOR[]={1,2,0,0};
  static int P_CYC[]={3,0,0,0};
  static int P_ISO[]={4,3,1,0};
  static int P_NEO[]={5,4,0,1};
  static int P_SEC[]={6,3,1,0};
  static int P_TER[]={7,4,0,1};
  int a,b=((n==1)&&(type==ALK_NOR)); // b=1 ssi methane: un seul C de degré 0

  switch(Q->code){

  case QUERY_END:
    Q->wrap=NULL; // ne pas faire free() car pointe sur une variable static
    return 0;

  case QUERY_INIT:
    switch(type){
    case ALK_NOR: Q->wrap=P_NOR; break;
    case ALK_CYC: Q->wrap=P_CYC; break;
    case ALK_ISO: Q->wrap=P_ISO; break;
    case ALK_NEO: Q->wrap=P_NEO; break;
    case ALK_SEC: Q->wrap=P_SEC; break;
    case ALK_TER: Q->wrap=P_TER; break;
    }
    if(n<Q->wrap[0]) RET_n(0);
    RET_n(3*n+2*(type!=ALK_CYC));

  case QUERY_NAME:
    strcpy(Q->name,(Q->i<n)?"C":"H");
    return 0;

  case QUERY_ADJ:;
    int i=Q->i,j=Q->j;
    if((i<n)&&(n<=j)){ // i dans C et j dans H
      if(b) RET_a(1); // cas du methane qui n'a qu'un seul C
      j-=n;
      if(j<3*Q->wrap[1]) RET_a(j/3==i); // deg(j)=1
      j-=3*Q->wrap[1],i-=Q->wrap[1];
      if(j<1*Q->wrap[2]) RET_a(j/1==i); // deg(j)=3
      j-=1*Q->wrap[2],i-=Q->wrap[2]+Q->wrap[3];
      RET_a(j/2==i);                    // deg(j)=2
    }
    if(j>=n) RET_a(0); // i et j >=n => pas d'arête

    switch(type){ // i et j sont dans C

    case ALK_NOR:
      // 0-2-...-1
      RET_a((j-i==n-1)||((j==i+1)&&(i>=1)));

    case ALK_CYC:
      // 0-1-2-...-0
      RET_a((j-i==n-1)||(j==i+1));

    case ALK_ISO:
      // 0
      /*  \          */
      // 1-3-4-...-2
      RET_a( ((i<2)&&(j==3))||
             ((i==2)&&(j==n-1))||
             ((j==i+1)&&(i>=3))
             );

    case ALK_NEO:
      // 0
      /*  \          */
      // 1-4-5-...-3
      //  /
      // 2
      RET_a( ((i<3)&&(j==4))||
             ((i==3)&&(j==n-1))||
             ((j==i+1)&&(i>=4))
             );

    case ALK_SEC:
      //     4-...-1
      //    /
      // 0-3-a-...-2
      a=(n-4)/2+4;
      RET_a( ((i==0)&&(j==3))||
             ((i==1)&&(j==a-1))||
             ((i==2)&&(j==n-1))||
             ((i==3)&&(j==a))||
             ((j==i+1)&&(i>=3)&&(j<a))||
             ((j==i+1)&&(i>=a))
             );

    case ALK_TER:
      //     5-...-1
      //    /
      // 0-4-a-...-2
      /*    \        */
      //     b-...-3
      a=(n-5)/3+5;
      b=a+(n-a)/2;
      RET_a( ((i==0)&&(j==4))||
             ((i==1)&&(j==a-1))||
             ((i==2)&&(j==b-1))||
             ((i==3)&&(j==n-1))||
             ((i==4)&&(j==a))||
             ((i==4)&&(j==b))||
             ((j==i+1)&&(i>=4)&&(j<a))||
             ((j==i+1)&&(i>=a)&&(j<b))||
             ((j==i+1)&&(i>=b))
             );
    }

  }
  return 1;
}


int mycielski(query* const Q)
/*
  Utilise i<j.
  Modifie Q->i et Q->j.
*/
{
  int ki,kj,b,k,t;
  switch(Q->code){

  case QUERY_INIT:
    k=Q->param[0];
    RET_n((k<2)? 0 : 3*(1<<(k-2))-1);

  case QUERY_ADJ:
    ki=ceil(log2((double)(Q->i+2)/3.));
    kj=ceil(log2((double)(Q->j+2)/3.));
    k=3*(1<<kj)-2; /* rem: k est pair */
    b=(Q->j==k);
    if(ki==kj) RET_a(b);
    if(b) RET_a(0);
    t=Q->j-(k/2);
    if(t==Q->i) RET_a(0);
    if(Q->i<t){ Q->j=t; return mycielski(Q); }
    Q->j=Q->i;Q->i=t;
    return mycielski(Q);

  }
  return 1;
}


int windmill(query* const Q)
{
  switch(Q->code){
  case QUERY_INIT: RET_n(2*Q->param[0]+1);
  case QUERY_ADJ: RET_a((Q->i==0)||((Q->i&1)&&(Q->j==Q->i+1)));
  }
  return 1;
}


int matching(query* const Q)
/*
  Utilise i<j, et marche en orienté.
  On pourrait utiliser aussi: "fdrg 2n 1 ."
*/
{
  switch(Q->code){
  case QUERY_INIT: RET_n(2*Q->param[0]);
  case QUERY_ADJ: RET_a((Q->i==Q->j-1)&&(Q->j&1));
  }
  return 1;
}


int ring(query* const Q)
/*
  Marche en orienté.
  Q->param[0]=k+1
  Q->param[1]=n
  Q->param[2..k+2]=cordes c_i>=-n
*/
{
  int const t=Q->param[0]+1;
  int const n=Q->param[1];
  int u;

  switch(Q->code){

  case QUERY_INIT:
    for(u=2;u<t;u++) if(Q->param[u]<-n) Erreur(6); // paramètre incorrect
    RET_n(n);

  case QUERY_ADJ:;
    int const b=!(Q->directed);
    for(u=2;u<t;u++){
      if(Q->j==((Q->i+Q->param[u]+n)%n)) RET_a(1);
      if(b && (Q->i==((Q->j+Q->param[u]+n)%n))) RET_a(1);
    }
    RET_a(0);
  }

  return 1;
}


int cage(query* const Q)
/*
  Marche en orienté.
  Q->param[0]=k+1
  Q->param[1]=n
  Q->param[2..k+2]=cordes c_i>=-n
*/
{
  int const k=Q->param[0]-1;
  int const n=Q->param[1];

  switch(Q->code){

  case QUERY_INIT:
    if(k<1) Erreur(6); // paramètre incorrect
    for(int i=0;i<k;i++) if(Q->param[i+2]<-n) Erreur(6); // paramètre incorrect
    RET_n(n);

  case QUERY_ADJ:
    if(Q->j==(Q->i+1)%n) RET_a(1); // cycle
    if(Q->j==(Q->i+Q->param[(Q->i%k)+2]+n)%n) RET_a(1); // corde
    if(Q->directed) RET_a(0);
    if(Q->i==(Q->j+1)%n) RET_a(1);
    if(Q->i==(Q->j+Q->param[(Q->j%k)+2]+n)%n) RET_a(1);
    RET_a(0);
  }

  return 1;
}


int crown(query* const Q)
/*
  Utilise i<j.
*/
{
  int k=Q->param[0];
  switch(Q->code){
  case QUERY_INIT: RET_n(2*k);
  case QUERY_ADJ: RET_a((Q->i<k)&&(Q->j>=k)&&(Q->i!=(Q->j-k)));
  }
  return 1;
}


int fan(query* const Q)
/*
  Utilise i<j.
  On pourrait utiliser aussi: "grid 1 p -apex q"
*/
{
  int const p=Q->param[0];
  int const q=Q->param[1];
  switch(Q->code){
  case QUERY_INIT: RET_n(p+q);
  case QUERY_ADJ: RET_a(((Q->j==Q->i+1)&&(Q->j<p))||((Q->i<p)&&(Q->j>=p)));
  }
  return 1;
}


int split(query* const Q)
/*
  Utilise i<j.
  On pourrait utiliser aussi: "ring p . -not -apex q"
*/
{
  switch(Q->code){
  case QUERY_INIT: RET_n(Q->param[0]);
  case QUERY_ADJ: RET_a((Q->i<Q->param[1])||(Q->j<Q->param[1]));
  }
  return 1;
}


int chess(query* const Q)
{
  int const p=Q->param[0];
  int const q=Q->param[1];

  switch(Q->code){

  case QUERY_NAME:
    name_base(Q->name,Q->i,Q->param[0],2,",","()",1);
    return 0;

  case QUERY_INIT: RET_n(p*q);

  case QUERY_ADJ:;
    int const x=Q->param[2];
    int const y=Q->param[3];
    int const xi=Q->i%p;
    int const yi=Q->i/p;
    int const xj=Q->j%p;
    int const yj=Q->j/p;
    RET_a(((abs(xi-xj)==x)&&(abs(yi-yj)==y))||((abs(xi-xj)==y)&&(abs(yi-yj)==x)));
  }

  return 1;
}


int grid(query* const Q)
/*
  Modifie Q->i et Q->j.
*/
{
  int x,y,k,z,p,h,b;
  int const d=Q->param[0];

  switch(Q->code){

  case QUERY_NAME:
    z=1; /* z=vrai ssi toutes les dimensions sont < 10 */
    int R[DIMAX];
    for(k=0;k<d;k++){
      b=Q->param[k+1];
      R[k]=Q->i%b;
      Q->i /= b;
      z &= (b<11);
    }
    name_vector(Q->name,R,d,(z?"":","),(z?"":"()"),0,"%i");
    return 0;

  case QUERY_INIT:
    if(d<0) Erreur(6); // paramètre incorrect
    if(d>DIMAX) Erreur(4);
    free(Q->wrap); ALLOC(Q->wrap,d);
    for(Q->n=1,k=0;k<d;k++){
      p=Q->param[k+1];
      Q->wrap[k]=(p<0);
      p=abs(p);
      Q->param[k+1]=p;
      Q->n *= p;
    }
    return 0;

  case QUERY_END:
    free(Q->wrap); Q->wrap=NULL;
    return 0;

  case QUERY_ADJ:
    z=h=k=b=0;
    while((k<d)&&(b<2)&&(h<2)){
      p=Q->param[k+1];
      x=Q->i%p;
      y=Q->j%p;
      h=abs(x-y);
      if(h==0) z++;
      if((h>1)&&(Q->wrap[k])&&(((x==0)&&(y==p-1))||((y==0)&&(x==p-1)))) h=1;
      if(h==1) b++;
      Q->i /= p;
      Q->j /= p;
      k++;
    }
    RET_a((b==1)&&(z==(d-1)));
  }

  return 1;
}


int klein(query* const Q)
/*
  Positionne les points selon une grille p x q.
*/
{
  int const p=abs(Q->param[0]);
  int const q=abs(Q->param[1]);

  switch(Q->code){

  case QUERY_END:
    return free_pos(Q);

  case QUERY_INIT:
    if((p<1)||(q<1)) Erreur(6);
    SET_n(p*q);
    ALLOCZ(Q->xpos,Q->n,_i%q); // fixe les coordonnées X
    ALLOCZ(Q->ypos,Q->n,_i/q); // fixe les coordonnées Y
    SETT.XYtype=XY_USER; // coordonnées fixées par l'utilisateur
    return InitXY(Q); // pour les options -xy noise/scale ...

  case QUERY_NAME:;
    int R[]={ Q->i%q, Q->i/q };
    name_vector(Q->name,R,2,",","()",0,"%i");
    return 0;

  case QUERY_ADJ:;
    int const xi=Q->i%q;
    int const yi=Q->i/q;
    int const xj=Q->j%q;
    int const yj=Q->j/q;
    // adjacence grille
    if((xi==xj)&&(abs(yi-yj)==1)) RET_a(1);
    if((yi==yj)&&(abs(xi-xj)==1)) RET_a(1);
    // wrap ou twist
    int const p1=p-1;
    int const q1=q-1;
    int const t0=Q->param[0]<0; // Q->param[0] twist ?
    int const t1=Q->param[1]<0; // Q->param[1] twist ?
    if( (((xi==0)&&(xj==q1))||((xi==q1)&&(xj==0)))&&
        ((t0&&(yi+yj==p1))||((!t0)&&(yi==yj))) ) RET_a(1);
    if( (((yi==0)&&(yj==p1))||((yi==p1)&&(yj==0)))&&
        ((t1&&(xi+xj==q1))||((!t1)&&(xi==xj))) ) RET_a(1);
    RET_a(0);
  }

  return 1;
}


int clebsch(query* const Q)
{
  if((Q->code==QUERY_ADJ)&&((Q->i|Q->j)==Q->n-1)&&((Q->i&Q->j)==0)) RET_a(1);
  /* sommets opposés */
  return grid(Q);
}


int collatz(query* const Q)
/*
  Graphe orienté contenant éventuellement des boucles.

  Entrées:
   param[0]=2k+1, k>=1
   param[1]=n, n<>0
   param[2+2i]=a_i, i=0..k-1
   param[3+2i]=b_i, i=0..k-1

  Sorties:
   rep[u]=successeur du sommet u
   wrap[u]=valeur du sommet u

  Le successeur d'un sommet u de valeur x est défini par la
  transformation C(x) = (a_i*x+b_i)/k où i=x%k. On souhaite calculer
  l'image itérée par C de tous les entiers x=1..|n|. On s'arrête
  lorsque tous les entiers générés ont un successeur déjà calculé.
  Comme le processus pourrait ne pas s'arêter, on s'arrête si le
  nombre d'entiers générés dépassent n^2.

  Le principe, pour n<0 (mode "volume"), est de maintenir une liste
  (une file implémentée par une paire de tableaux extensibles avec une
  stratégie doublante) des sommets avec valeur (tableau wrap) et
  successeur (tableau succ). Au départ on a wrap[u]=u+1 pour u=0..n-1
  en laissant succ[u] indéterminé à -1. Puis pour chacun des sommets u
  de wrap on calcule w=C(wrap[u]). Si w est déjà dans wrap, disons
  w=wrap[v], on pose simplement succ[u]=v. Sinon, on ajoute un nouveau
  sommet à wrap qui sera à traiter.

  Le principe est similaire pour n>0 (mode "intervalle"). La
  différence est que la liste est initialisée avec la valeur 1 et la
  transformation inverse C⁻¹(x) est considérée. On cherche donc les
  images inverses, si elles existent, pour chaque i=0..k-1. Il faut
  que k*x-b_i soit divisible par a_i sinon l'image inverse n'existe
  pas. On s'arrête lorsque les n premiers sommets ont été créés.
*/
{
  switch(Q->code){

  case QUERY_NAME:
    name_base(Q->name,Q->wrap[Q->i],10,0,"","",0);
    return 0;

  case QUERY_END:
    free(Q->wrap); Q->wrap=NULL;
    free_graph(Q->G); Q->G=NULL;
    return free_rep(Q);

  case QUERY_ADJ:
    return adjacency_rep(Q);

  case QUERY_GRAPH:
    return graph_rep(Q);

  case QUERY_INIT:
    Q->k=1; // pour adjacency_rep()
    int u=Q->param[0]; // il faut u impair >= 3
    if((u<3)||((u&1)==0)) Erreur(6); // paramètre incorrect
    int const k=(u>>1); // k=nombre de paramètres a_i,b_i
    int n=Q->param[1],b=(n>=0),i,t,tmax,s,w,m;
    if(n==0) RET_n(0); // graphe vide

    // b = 1 ssi mode "volume", 0 si mode "intervalle"
    // t = taille courante des tableaux extensibles (wrap et succ)
    // tmax = taille maximale des tableaux
    // s = nombre de valeurs dans wrap

    if(b){
      s=1;
      t=tmax=n;
      for(i=0;i<k;i++) // vérifie que les a_i sont tous non-nuls
        if(Q->param[2+(i<<1)]==0) Erreur(6); // paramètre incorrect
      for(i=0;i<k;i++) // vérifie que aᵢ·i + bᵢ ≡ 0 (mod k) pour tous les i
        if((Q->param[2+(i<<1)]*i+Q->param[3+(i<<1)])%k) Erreur(18);
    }else{
      s=-n;
      t=s<<1; // taille de wrap = 2|n| au départ
      tmax=n*n; // taille max = n^2
    }

    NALLOC(int,wrap,t); // wrap[u]=valeur du sommet u
    NALLOC(int,succ,t); // succ[u]=sommet successeur du sommet u
    // initialisation des s premières valeurs pour wrap et succ
    for(u=0;u<s;u++) wrap[u]=u+1, succ[u]=-1;

    n=i=0; // n = sommet courant de wrap à traiter, n∈[0,s[
    while(n<s){ // reste-t'il des sommets à traiter ?
      m=n; // copie du sommet courant n qui va être incrémenté

      // détermine la valeur w et incrémente n si nécessaire
      if(b){
        w=k*wrap[n]-Q->param[3+(i<<1)]; // w=k*x-b_i
        u=Q->param[2+(i<<1)]; // u=a_i
        i++; if(i==k) i=0, n++; // prochains coefficients et/ou prochain n
        if(w%u) continue; // si a_i ne divise pas w
        w /= u; // si oui, on divise, w = valeur du prédécesseur de n
      }else{
        i=(wrap[n]%k)<<1;
        w=(Q->param[2+i]*wrap[n]+Q->param[3+i])/k; // w = valeur du successeur de n
        n++;
      }
      if(w<=0) continue; // on saute les valeurs négatives (out of range)
      for(u=0;(u<s)&&(w!=wrap[u]);u++); // cherche w dans wrap[0..s[, u=position
      if(u==s){ // w n'est pas dans wrap -> ajoûte le sommet u à wrap
        if(s==tmax) break; // nombre max de sommets attend
        if(s==t){ // s=taille de wrap -> double wrap (et succ)
          t <<= 1;
          REALLOC(wrap,t);
          REALLOC(succ,t);
        }
        wrap[s]=w;  // initialise la valeur du nouveau sommet
        succ[s]=-1; // initialise son successeur (par défaut aucun)
        s++; // un sommet de plus dans wrap
      }
      // w est en position u dans wrap
      if(b) succ[u]=m; // le prédécesseur de n est u
      else succ[m]=u;  // le successeur de n est u
    }

    n=s; // n=nombre de sommets du graphe
    SET_n(n); // fixe le nombre de sommets du graphe
    ALLOC2(Q->rep,n,1);
    for(u=0;u<n;u++) Q->rep[u][0]=succ[u];
    free(succ);
    REALLOC(wrap,n);
    free(Q->wrap);
    Q->wrap=wrap; // pour calculer Q->name
    return 0;
  }

  return 1;
}


int rplg(query* const Q)
/*
  Q->param[0]=n
  Q->dparam[0]=t
  Q->dparam[1]=∑_i w_i
  Q->drep[i][0]=degré moyen du sommet i = (n/(i+1))^(1/(t-1))
*/
{
  switch(Q->code){

  case QUERY_END:
    free(Q->drep);
    return 0;

  case QUERY_ADJ:
    RET_a( (RAND01 < (Q->drep[Q->i][0]*Q->drep[Q->j][0]/Q->dparam[1])) );

  case QUERY_INIT:
    SET_n(Q->param[0]);
    int const t=Q->dparam[0];
    if(t<=1) Erreur(6); // paramètre incorrect
    double const n=Q->n;
    double const c=1.0/(t-1.0);
    double s=0;

    ALLOC2(Q->drep,Q->n,1);
    for(int k=0;k<Q->n;k++) s += (Q->drep[k][0]=pow(n/((double)k+1.0),c));
    Q->dparam[1]=s;

    return 0;
  }

  return 1;
}


int butterfly(query* const Q)
/*
  Modifie Q->i et Q->j.
*/
{
  int d=Q->param[0]+1; /* d=dim+1 */
  switch(Q->code){

  case QUERY_INIT:
    d--;         /* d=dim */
    Q->n=(1<<d); /* n=2^dim */
    Q->n *= d+1; /* n=(dim+1)*2^dim */
    return 0;

  case QUERY_ADJ:;
    int x=Q->i/d;Q->i%=d; /* i -> (x,i) = (mot binaire,niveau) */
    int y=Q->j/d;Q->j%=d; /* j -> (y,j) = (mot binaire,niveau) */

    if(Q->j==Q->i+1) RET_a((x==y)||((x^y)==(1<<Q->i)));
    if(Q->i==Q->j+1) RET_a((x==y)||((x^y)==(1<<Q->j)));
    RET_a(0);
  }

  return 1;
}


int debruijn(query* const Q)
{
  int const d=Q->param[0];
  int const b=Q->param[1];
  int k;

  switch(Q->code){

  case QUERY_INIT:
    if((d<0)||(b<1)) RET_n(0); // il faut d>=0 et b>=1
    for(Q->n=1,k=0;k<d;k++) Q->n *= b;
    return 0;

  case QUERY_ADJ:;
    int const x=Q->j-(Q->i*b)%Q->n;
    int const y=Q->i-(Q->j*b)%Q->n;
    RET_a(((0<=x)&&(x<b))||((0<=y)&&(y<b)));
  }

  return 1;
}


int barbell(query* const Q)
/*
  Utilise i<j.
*/
{
  int const n1=abs(Q->param[0]);
  int const n2=abs(Q->param[1]);
  int const p=Q->param[2];
  switch(Q->code){

  case QUERY_INIT:
    RET_n(n1+n2+p-1);

  case QUERY_ADJ:
    if(Q->j<n1){
      if(Q->param[0]<0) RET_a((Q->j==Q->i+1)||((Q->i==0)&&(Q->j==n1-1))); /* cycle 1 */
      RET_a(1); /* clique 1 */
    }
    if(Q->i>=n1-1+p){
      if(Q->param[1]<0) RET_a((Q->j==Q->i+1)||((Q->i==n1-1+p)&&(Q->j==n1+n2+p-2))); /* cycle 2 */
      RET_a(1); /* clique 2 */
    }
    if((n1-1<=Q->i)&&(Q->j<n1+p)) RET_a((Q->j-Q->i==1)); /* chemin */
    RET_a(0);
  }

  return 1;
}


int shuffle(query* const Q)
{
  int n=Q->param[0];
  switch(Q->code){

  case QUERY_NAME:
    name_base(Q->name,Q->i,2,n,"","",0);
    return 0;

  case QUERY_INIT:
    RET_n(1<<n);

  case QUERY_ADJ:
    if((Q->i>>1)==(Q->j>>1)) RET_a(1);
    n=Q->n/2;
    if(Q->j==((Q->i<<1)%Q->n+(Q->i>=n))) RET_a(1);
    if(Q->j==((Q->i>>1)+((Q->i&1)?n:0))) RET_a(1);
    RET_a(0);
  }

  return 1;
}


int kautz(query* const Q)
/*
  A chaque sommet i, qui est entier de [0,b*(b-1)^(d-1)[, on associe
  un mot (x_1,...,x_d) codée sous la forme d'un entier rep[i][0] de
  [0,b^d[ (d lettres sur un alphabet à b lettres). Alors i et j sont
  adjacents dans le Kautz ssi rep[i][0] et rep[j][0] sont adjacents
  dans le De Bruijn.

  param[] = d b x y où
   x = #sommets du De Buijn = b^d
   y = #sommets du Kautz    = b*(b-1)^(d-1)
*/
{
  int d,b,k,u,q,r,s,t,x;
  switch(Q->code){

  case QUERY_END:
    return free_rep(Q);

  case QUERY_INIT:
    d=Q->param[0];
    b=Q->param[1];
    if((d<1)||(b<2)) RET_n(0); // il faut d>=1 et b>=2
    Q->n=x=b;
    t=b-1;
    for(k=1;k<d;k++){
      Q->n *= t;
      x *= b;
    }
    TEST_n; // fin si n<0
    Q->param[2]=x;    /* #sommets de De Bruijn */
    Q->param[3]=Q->n; /* #sommets de Kautz */
    ALLOC2(Q->rep,Q->n,1);

    for(u=0;u<Q->n;u++){ /* pour tous les sommets faire .. */
      /* On voit un sommet u comme (r,s2...sd) avec r dans [0,b[ et
         s_i de [0,b-1[. On le convertit en (x1,...,xd) avec xd=r et
         x_(d-1)=s2 ou s2+1 suivant si s2<r ou pas, etc. */
      r=x=u%b;
      q=u/b;
      for(k=1;k<d;k++){
        s=q%t;
        s+=(s>=r);
        r=s;
        q=q/t;
        x=x*b+r;
      }
      Q->rep[u][0]=x;
    }
    return 0;

  case QUERY_ADJ:
    Q->n=Q->param[2]; /* modifie le nb de sommets */
    Q->i=Q->rep[Q->i][0];
    Q->j=Q->rep[Q->j][0];
    debruijn(Q); /* adjacence écrite dans Q->a */
    Q->n=Q->param[3]; /* rétablit le nb de sommets */
    return 0;
  }

  return 1;
}


int ggosset(query* const Q)
/*
  ggosset p d_1 v_1 ... d_k v_k
  Q->param[0..2k+2[ = 2k+1 p d_1 v_1 ... d_k v_k d

  On ajoute un dernier paramètre Q->param[2+2*k]=d_1+...+d_k pour
  accélérer le test d'adjacence. Attention! l'ajout de ce paramètre
  pourrait ne pas tenir dans le tableau Q->param.

  Les sommets sont toutes les permutations différentes du vecteur
  d'entiers (v_1,..,v_1, ..., v_k,..,v_k) et de son opposé
  (-v_1,..,-v_1, ..., -v_k,..,-v_k) telles que le nombre de valeurs
  v_t est d_t. On pose Q->rep[i] = vecteur du sommet i qui est de
  taille d=d_1+...+d_k. On a l'arête i-j ssi le produit scalaire entre
  Q->rep[i] et Q->rep[j] vaut p.

  Pour calculer tous les vecteurs possibles de taille d (les sommets)
  à partir de (v_1...v_1,...,v_k...v_k) on procède comme suit (codage
  d'un multi-ensemble à k valeurs):

  On choisit les positions de v_1 (il y en a Binom(d,d_1) possibles),
  puis on choisit les positions de v_2 parmi les d-d_1 restantes (il y
  en a Binom(d-d_1,d_2)), puis les positions de v_3 parmi les
  d-(d_1+d_2) retantes, etc. Pour chaque t, les positions des d_t
  valeurs v_t sont codées par un sous-ensemble S[t] de [0,d[ de taille
  d_t.
*/
{
  int d,t,p,m,u,v,c,z,**S;

  switch(Q->code){

  case QUERY_END:
    return free_rep(Q);

  case QUERY_NAME:
    name_vector(Q->name,Q->rep[Q->i],Q->param[1+Q->param[0]],",","[]",1,"%i");
    return 0;

  case QUERY_ADJ:
    /* calcule le produit scalaire de Q->rep[i] et Q->rep[j] */
    d=Q->param[1+Q->param[0]]; // d=sum_i d_i
    for(p=t=0;t<d;t++) p += Q->rep[Q->i][t]*Q->rep[Q->j][t];
    RET_a( (p==Q->param[1]) );

  case QUERY_INIT:;
    int const k=Q->param[0]>>1;
    if(k<=0) RET_n(0);

    /* calcule d=∑_i d_i pour accélérer l'adjacence */
    for(d=t=0;t<k;t++){
      p=Q->param[2+2*t]; if(p<1) Erreur(6); // paramètre incorrect
      d+=p;
    }
    Q->param[1+Q->param[0]]=d; // écrit la somme à la fin des paramètres

    /* calcule Q->n = 2*∏_i binomial(d-(∑_{j<i} d_i),d_i) */
    m=d; Q->n=2;
    for(t=2;m>0;t += 2){
      p=Q->param[t]; // p=d_i
      Q->n *= Binom(m,p);
      m -= p; // m=d-sum_{j<i}d_i
    }
    TEST_n; // fin si graphe vide
    ALLOC2(Q->rep,Q->n,d); // vecteur de taille d représentant les sommets
    NALLOC(int,P,d); // tableau intermédiaire
    ALLOC2(S,k,d); // on réserve k tableaux (sous-ensembles) de taille <= d
    for(t=0;t<k;t++) NextSet(S[t],-1,d); // initialise les sous-ensembles
    // NB: taille |S[t]|=d_{t-1}=Q->param[2+2t] et v_{t-1}=Q->param[3+2t]

    for(u=0;u<Q->n;u+=2){
      /* Pour chaque sommet u on fait:

         1. on remplit rep[u] et rep[u+1] à partir des sous-ensembles S[0]...S[k-1]
         2. on incrémente les sous-ensembles S[0]...S[k-1]

         Pour l'étape 1, il faut passer par un tableau intermédiaire P
         puis remplir rep[u] et rep[u+1] à partir de P. Supposons d=5,
         k=3, et S[0]={1,3} S[1]={1}, S[2]={0,1}.  On met dans P les
         indices t des S[t] aux bons emplacements comme suit:

           - au départ P est vide: P={-,-,-,-,-}
           - puis on ajoute S[0]:  P={-,0,-,0,-}
           - puis on ajoute S[1]:  P={-,0,1,0,-}
           - puis on ajoute S[2]:  P={2,0,1,0,2}
      */

      /* Calcule P */
      for(t=0;t<d;t++) P[t]=-1; /* tableau vide au départ */
      for(t=0;t<k;t++){ /* pour chaque sous-ensemble S[t] */
        m=-1;
        z=Q->param[2+2*t]; /* z=d_t */
        for(p=v=0;p<z;p++){ /* on parcourt S[t] */
          /* mettre t dans la S[t][p]-ème case vide de P à partir de l'indice v */
          /* utilise le fait que dans S[t] les nombres sont croissant */
          /* v=position courante de P où l'on va essayer d'écrire t */
          /* c=combien de cases vides de P à partir de v faut-il encore sauter ? */
          /* si P[v]=-1 et c=0 alors on écrit P[v]=t */
          c=S[t][p]-m;
          m=S[t][p]; /* mémorise l'ancienne valeur de S[t][p] */
          while(c>0){
            if(P[v]<0){
              c--;
              if(c==0) P[v]=t; /* écrit t et passe à la case suivante */
            }
            v++;
          }
        }
      }

      /* Remplit rep[u] et rep[u+1] grâce au tableau P (et incrémenter u) */
      for(t=0;t<d;t++){
        v=Q->param[3+2*P[t]]; /* valeur v_t à écrire */
        Q->rep[u][t]=v;
        Q->rep[u+1][t]=-v;
      }

      /* Incrémente S[0]...S[k-1] grâce à NextSet() */
      t=0; /* on commence avec S[0] */
      m=d; /* S[t] dans {0...d-2} */
      v=2; /* Q->param[v] = taille de S[t] */
      while((t<k)&&(!NextSet(S[t],m,Q->param[v]))){
        t++; /* si S[t] fini on passe à S[t+1] */
        m -= Q->param[v];
        v += 2;
      }
      /* si t=k alors on a atteint le dernier sommet */
    }

    free(P);
    free(S);
    return 0;
  }

  return 1;
}


int schlafli(query* const Q)
/*
  Utilise ggosset() et modifie Q->param[].

  Sous-graphe induit par le voisinage d'un sommet du graphe de Gosset
  qui a deux fois plus de sommets. Les voisins V du sommets 0 de
  Gosset sont, pour un sommet de Schlafi u=0..26 (liste obtenue par
  "gengraph gosset -format vertex 0"):

     u = 0 1 2 3 4  5  6  7  8  9  10 11 12 13 14 15 16 17 18 19 20 21 22 23 24 25 26
     V = 2 4 6 8 11 12 14 17 19 20 22 25 27 29 30 32 35 37 39 41 42 44 47 49 51 53 55

  2u+2 = 2 4 6 8 10 12 14 16 18 20 22 24 26 28 30 32 34 36 38 40 42 44 46 48 50 52 54
     d = 0 0 0 0 +1 0  0  +1 +1 0  0  +1 +1 +1 0  0  +1 +1 +1 +1 0  0  +1 +1 +1 +1 +1
       = 00  001    0011        00111          001111            0011111

  Ainsi V[u] est proche de 2u+2. La différence d[u] est 0 ou 1. Plutôt
  que de stocker V[u], on pourrait calculer par V[u] = 2u+2+d[u]. La
  suite d[u] est particulière. Elle forme des blocs 00, 001, 0011,
  00111, ... de la forme 001^b pour b=0..5. La position du début de
  ces bloc dans d[] vaut pos(b) = 0,2,5,9,14,20 pour b=0..5, soit
  encore pos(b) = (b+1)(b+2)/2-1. Du coup d[u] = ((u-pos(b))>1) où b
  est le plus grand entier tq pos(b) <= u.

  Comment calculer ce b ?
  1. x=2*u+2; // cherche le +grand b tq (b+1)*(b+2)<=x
  2. b=floor(sqrt(x))-1; // le +grand b tq (b+1)^2<=x (surestimation)
  3. if(x<(b+1)*(b+2)) b--; // si on avait pris b trop grand
*/
{
  switch(Q->code){

  case QUERY_END:
  case QUERY_NAME:
  case QUERY_ADJ:
    return ggosset(Q);

  case QUERY_INIT:
    /* paramètres identiques à gosset */
    Q->param[0]=5; Q->param[1]=8;
    Q->param[2]=2; Q->param[3]=3; Q->param[4]=6; Q->param[5]=-1;
    ggosset(Q); // calcule Q->rep[0..Q->n[, avec Q->n=56

    int u,x,b;
    for(u=0;u<27;u++){
      x=2*u+2;
      b=(int)(sqrt(x))-1;
      if(x<(b+1)*(b+2)) b--;
      x+=(u-(b+1)*(b+2)/2)>0; // x=(2u+2)+((u-pos(b))>1) = voisin dans Gosset
      Q->rep[u]=Q->rep[x]; // NB: u<x
    }
    // pas besoin de libérer les autres pointeurs Q->rep[26..56[ car
    // le free() de QUERY_END ne dépend pas de Q->n
    Q->n=27;
    return 0;

  }
  return 1;
}


int linial(query* const Q)
/*
  Q->rep[i][0..t[ = représentation du nom du sommet i = sa vue.
*/
{
  int const m=Q->param[0];
  int const t=Q->param[1];
  int k,u;

  switch(Q->code){

  case QUERY_END:
    return free_rep(Q);

  case QUERY_NAME:
    if(m<10) name_vector(Q->name,Q->rep[Q->i],t,"","",1,"%i");
    else name_vector(Q->name,Q->rep[Q->i],t,",","()",1,"%i");
    return 0;

  case QUERY_INIT:
    if((m<t)||(t<1)||(m<2)) RET_n(0); /* il faut m>=t>=1 et m>=2*/
    for(Q->n=1,k=m-t+1;k<=m;k++) Q->n *= k; /* calcul Q->n */
    ALLOC2(Q->rep,Q->n,t);
    NALLOC(int,S,t);
    NALLOC(int,P,t);
    NextArrangement(S,P,-1,t); /* initialisation de S et P */
    for(u=0;u<Q->n;u++){ /* génère tous les arrangements */
      for(k=0;k<t;k++) Q->rep[u][k]=S[P[k]];
      NextArrangement(S,P,m,t);
    }
    free(P);
    free(S);
    return 0;

  case QUERY_ADJ:
    if((Q->rep[Q->i][0]!=Q->rep[Q->j][t-1])||(m==t)){
      for(u=1,k=0;u<t;u++,k++) if(Q->rep[Q->i][u]!=Q->rep[Q->j][k]) break;
      if(u==t) RET_a(1);
    }
    if(Q->i<Q->j){ SWAP(Q->i,Q->j); return linial(Q); }
    RET_a(0);
  }

  return 1;
}


int linialc(query* const Q)
/*
  Comme Linial ou presque.
*/
{
  if(Q->code==QUERY_INIT){
    int const m=Q->param[0];
    int const t=Q->param[1];
    int const m1=m-1;
    if((m<t)||(t<0)||(m<2)) RET_n(0); /* il faut m>=t>=0 et m>=2*/
    int u,k,v,x,y;
    for(Q->n=m,k=1;k<t;k++) Q->n *= m1; /* calcule Q->n=m*(m-1)^t */
    ALLOC2(Q->rep,Q->n,t);
    /* on transforme u en (x0,x1,...x_t) avec x0 in [0,m[ et x_i in [0,m-1[ */
    for(u=0;u<Q->n;u++){
      x=Q->rep[u][0]=(u%m);
      for(v=u/m,k=1;k<t;k++){
        y = v%m1; /* y in [0,m-1[ */
        v /= m1;
        x=Q->rep[u][k]=y+(y>=x); /* si x=y, on incrémente y */
      }
    }
    return 0;
  }

  return linial(Q);
}


int gpstar(query* const Q)
/*
  Q->rep[i][0...n[ = représentation de la permutation du sommet i.
*/
{
  int const n=Q->param[0];
  int k,u;

  switch(Q->code){

  case QUERY_END:
    return free_rep(Q);

  case QUERY_NAME:
    if(n<10) name_vector(Q->name,Q->rep[Q->i],n,"","",1,"%i");
    else name_vector(Q->name,Q->rep[Q->i],n,",","()",1,"%i");
    return 0;

  case QUERY_INIT:
    if(n<=0) RET_n(0);
    for(Q->n=1,k=2;k<=n;k++) Q->n *= k;
    ALLOC2(Q->rep,Q->n,n); /* ici Q->n>0 */
    NALLOCZ(int,P,n,_i); /* initialise P */
    /* génère toutes les permutations */
    for(u=0;u<Q->n;u++){
      for(k=0;k<n;k++) Q->rep[u][k]=P[k]+1; /* copie P dans Q->rep */
      NextPermutation(P,n,NULL);
    }
    free(P);
    return 0;

  case QUERY_ADJ:
    /* distance de Hamming: on compte les différences entre les
       tableaux rep[i] et rep[j] */
    for(k=u=0;k<n;k++) u += (Q->rep[Q->i][k]!=Q->rep[Q->j][k]);
    RET_a((u==Q->param[1]));
  }

  return 1;
}


int pancake(query* const Q)
/*
  Utilise i<>j.
  Q->rep[i][0...n[ = représentation de la permutation du sommet i.
  On utilise Q->param[1] pour le signe de la permutation:
   s=+1 pour pancake()
   s=-1 pour bpancake()
*/
{
  switch(Q->code){

  case QUERY_END:
    return free_rep(Q);

  case QUERY_NAME:
    name_vector(Q->name,Q->rep[Q->i],Q->param[0]," ","",1,(Q->param[1]<0)?"%+i":"%i");
    return 0;

  case QUERY_INIT:
    gpstar(Q); // génère les n! permutations dans Q->rep
    Q->param[1]=1; // signe>0
    return 0;

  case QUERY_ADJ:
    /* test d'adjacence à partir de rep[i] et rep[j] */
    if(Q->i==Q->j) RET_a(0); // il est important d'avoir i<> j
    int const s=Q->param[1]; // signe pour le reversal
    int k=Q->param[0],z=0;
    do k--; while(Q->rep[Q->i][k]==Q->rep[Q->j][k]); // i<>j, donc on s'arrête toujours
    while((k>=0)&&(Q->rep[Q->i][k]==s*Q->rep[Q->j][z])) k--,z++; // teste le "reversal" signé
    RET_a((k<0)); // adjacent si préfixe=reversal
  }

  return 1;
}


int bpancake(query* const Q)
/*
  Q->rep[i][0...n[ = représentation de la permutation signée du sommet
  i. Il s'agit de n valeurs différentes (en valeur absolue) de
  {1,2,...,n,-1,-2,...,-n}. On évite soigneusement 0, car -0=+0.
*/
{
  if(Q->code==QUERY_INIT){

    Q->param[1]=-1; // signe<0
    int const n=Q->param[0];
    int k,p,q,t,c,u;
    if(n<=0) RET_n(0);
    for(t=1,k=2;k<=n;k++) t *= k; /* calcule t=n! */
    p=(1<<n); /* p=2^n */
    SET_n(p*t); /* Q->n=#sommets, forcément >0 */
    ALLOC2(Q->rep,Q->n,n); /* permutations signées représentant les sommets */
    NALLOCZ(int,P,n,_i); /* initialise une permutation P (non signée) */

    /* Génère toutes les permutations signées. On représente les
       signes par les bits de l'entier q=0...2^n-1. Si bit à 1 -> +1,
       sinon -> -1 */

    for(c=u=0;c<t;c++){ /* répète n! fois */
      for(q=0;q<p;q++,u++) /* répète 2^n fois */
        for(k=0;k<n;k++){ /* (1<<k)=mask=bit-0,bit-1,bit-2...,bit-(n-1) */
          Q->rep[u][k]=P[k]+1; /* copie P dans Q->rep avec le signe +/-1 */
          if(q&(1<<k)) Q->rep[u][k] *= -1; /* copie P dans Q->rep avec le signe +/-1 */
        }
      NextPermutation(P,n,NULL);
    }

    free(P);
    return 0;
  }

  return pancake(Q);
}


int pstar(query* const Q)
/*
  Q->rep[i][0...n[ = représentation de la permutation du sommet i.
  Presque comme gpstar() avec Q->param[1]=2.
*/
{
  if(Q->code==QUERY_ADJ){
    /* il faut deux différences dont le premier chiffre */
    Q->a=(Q->rep[Q->i][0]!=Q->rep[Q->j][0]);
    if(Q->a==0) return 0; // sinon comme gpstar() avec Q->param[1]=2
  }

  return gpstar(Q);
}


int gabriel(query* const Q)
/*
  L'initialisation et la terminaison sont communes à beaucoup de
  graphe géométriques. L'adjacence est en O(n). Il est important de
  tester les n sommets (même ceux supprimés par -delv), sinon le
  résultat n'est pas un sous-graphe.
*/
{
  switch(Q->code){

  case QUERY_END:
    return free_pos(Q);

  case QUERY_INIT:
    SET_n(Q->param[0]);
    return InitXY(Q);

  case QUERY_ADJ:;
    /* c=(xc,yc)=milieu du segment i-j */
    int const n=Q->param[0];
    double const xc=(Q->xpos[Q->i]+Q->xpos[Q->j])/2;
    double const yc=(Q->ypos[Q->i]+Q->ypos[Q->j])/2;
    double const r=min(Norme_dxy(fabs(xc-Q->xpos[Q->i]),fabs(yc-Q->ypos[Q->i])),
                       Norme_dxy(fabs(xc-Q->xpos[Q->j]),fabs(yc-Q->ypos[Q->j])));
    /*
      r=dist(c,i)=rayon du disque centré au milieu de i-j. Attention !
      en général r<>dist(i,j)/2 car ce n'est pas forcément la norme
      L2. À cause des arrondis, il est possible que r soit surestimé,
      et donc que dist(c,i)<>dist(c,j).  C'est pour cela qu'on prend
      r=min(dist(c,i),dist(c,j)).
    */

    int k;
    for(k=0;k<n;k++)
      if(Norme_dxy(fabs(xc-Q->xpos[k]),fabs(yc-Q->ypos[k]))<r) RET_a(0);
    RET_a(1);
  }

  return 1;
}


/*
  Une surface S de genre g orientée ou non, avec ou sans bord est
  modélisée par un polygone convexe régulier P à p=4g cotés numérotés
  de 0 à p-1 de manière alternée comme suit (on parle de polygone
  fondamental https://en.wikipedia.org/wiki/Fundamental_polygon). Le
  coté 0 est positionné verticalement et le plus à droit. Une fois le
  coté i positionné, le coté i+1 est, si i est pair, situé deux cotés
  après le coté i en tournant dans le sens direct (le sens contraire
  des aiguilles d'une montre), et si i est impair, situé deux cotés
  avant. Voir l'exemple suivant pour g=2.

                                   1
                                _______
                               /       \
                            3 /         \ 2
                             /           \
                             |           |
                           4 |     S     | 0
                             |           |
                             \           /
                            6 \         / 7
                               \_______/
                                   5

  Les cotés sont appariés pour former les coutures de S. La surface S
  possède donc 2g coutures. C'est la taille du tableau SETT.XYsurface
  codant la signature de S, c'est-à-dire la façon dont les coutures
  sont réalisées. Si l'on découpe S le long de ses coutures, alors on
  obtient tout simplement P. Le coté i est apparié au coté i+1 si i
  est pair, et au coté i-1 sinon. Dit autrement, le coté i est apparié
  avec le coté i^1 (i xor 1 = inversion du bit de poids faible de
  i). Les coutures sont numérotées de 0 à 2g-1, le numéro de la
  couture du coté i étant simplement i>>1 (soit floor(i/2)). Les cotés
  appariés doivent avoir la même longueur. Pour simplifier, on
  supposera que tous les cotés de P sont de même longueur, soit
  2sin(𝜋/p) en supposant que P est inscrit dans un cercle de rayon
  unité.

  Chaque couture de numéro c correspond donc à l'appariement des cotés
  2c et 2c+1. Elle possède une signature SETT.XYsurface[c] qui peut prendre
  trois valeurs (+1,-1,0) codant les trois façons de réaliser une
  couture. La signature >0 signifie que les cotés 2c et 2c+1 sont
  recollés sans inversion (handle) comme dans une surface
  orientable. La signature <0 signifie que les cotés 2c et 2c+1 sont
  recollés avec une inversion (crosscap) comme dans une surface
  non-orientable. Enfin, la signature =0 signifie que les cotés 2c et
  2c+1 forment un bord (ou trou) de la surface (border).

  On peut assembler des copies de P pour former un graphe de
  polygones. Ce graphe est a priori infini. Les sommets sont des
  copies de P recollés par les cotés appariés (les coutures) après
  rotation, translation voir renversement. Un polygone Q a autant de
  voisins qu'il a de coté i qui ne correspond pas à un bord (il faut
  donc que SETT.XYsurface[i>>1] soit non nul). On va voir ci-après qu'on
  peut en fait limiter le graphe des polygones à un arbre d'environ
  g^O(g) polygones. Un chemin sur la surface correspond donc à un
  chemin dans le graphe des polygones, passant d'un polygone à un
  polygone voisin chaque fois qu'il tranverse une couture.

  Pour obtenir le voisin R du coté i du polygone Q, on procède comme
  suit (qui reste valide pour le disque hyperbolique):

  1) on fait une copie de Q, appelée R, qu'on supperpose à Q;

  2) on fait une rotation de R correspondant à deux cotés du polygone
     (4𝜋/p) dans le sens direct si i est impair, et inverse si i est
     pair, si bien que les cotés i de Q et i^1 de R sont confondus;

  3) on effectue une inversion de R autour du coté i de Q, soit une
     symétrie par rapport au coté i. (Dans le cas hyperbolique, c'est
     une inversion par rapport à le cercle représentant le coté i);

  4) si la signature de la couture i>>1 est négative il faut de plus
     faire une symétrie axiale de R selon la perpendiculaire passant
     par le coté i^1 (=renversement).

  Sans avoir de preuve, on va supposer qu'une géodésique d'un point u
  à un point v sur la surface S correspond sur P (une fois S découpée)
  à une suite de segments de droite, chaque segment ayant comme
  extrémité u, v ou un point du périmètre de P. De plus, ces segments
  peuvent être juxtaposés pour former une droite allant de u à une
  copie de v dans l'un des polygones du graphe des polygones. On va
  aussi supposer qu'une géodésique ne coupe jamais deux fois la même
  couture. Ainsi on peut restreindre le graphe des polygones à un
  arbre dont la racine est une copie de P et de profondeur <= 2g, avec
  la restriction que polygone n'a pas de fils ni avec les cotés
  correspondant avec une couture déjà utilisée par un de ces ancêtres
  (en particulier par son père si ce n'est pas la racine).

  Ainsi, chaque point u de P se retrouve copié dans chacun des
  polygones de l'arbre. On repère chaque copie par la suite des
  numéros des cotés permettant de passer d'un polygone à son voisin,
  soit un chemin dans l'arbre des polygones. On supposera que les
  chemins sont valides, c'est-à-dire qu'il ne contient pas de coté
  correspondant à un bord et que deux cotés appariés ne se suivent
  jamais.

  double surface_geodesic(point u,point v,int *C,point *D)

  // construit la géodésique allant du point u au point v(C). Renvoie
  // la longueur de la géodésique ou -1 si elle n'existe pas. Pour
  // qu'elle existe il faut que la droite entre u et v(C) traverse
  // effectivement dans l'ordre les cotés indiqués par C. On renvoie
  // également dans le tableau D (qui sera supposé de taille assez
  // grande) la liste des points d'intersections de u à v(C).

  Ainsi pour trouver une géodésique entre u et v, il faut calculer une
  géodésique vers v(C) pour toutes les copies possibles de v, et de
  prendre la plus courte. Notons qu'elle existe bien toujours car la
  géodésique entre u et v(C) avec C={-1} existe toujours.

  Pour la construction d'une droite sur le disque poincaré, voir:
  https://en.wikipedia.org/wiki/Poincar%C3%A9_disk_model#Compass_and_straightedge_construction
*/


int surface_next(int *C){
/*
  Détermine le chemin valide (sans bord ni deux fois la même couture)
  immédiatement après le chemin C, vu comme un compteur qu'on essaye
  d'incrémenter. Renvoie 1 si on a pu le faire, 0 sinon. Le chemin
  doit être valide en entrée. Le chemin C identifie la copie d'un
  polygone en précisant la suite (terminée par -1) des cotés qu'il
  faut traverser depuis le polygone racine pour y arriver.

  On utilise la fonction comme ceci:

    C[0]=-1; // initialisation du chemin
    do{
    ...; // traitement du chemin C
    }while(surface_next(C)); // chemin suivant

  Ex:  signature: bb      signature: hb      signature: hh
       1 chemin:          3 chemin:          13 chemins:
         C = -1             C = -1             C = -1
                            C = 0 -1           C = 0 -1
                            C = 1 -1           C = 1 -1
                                               C = 2 -1
                                               C = 3 -1
                                               C = 2 0 -1
                                               C = 3 0 -1
                                               C = 2 1 -1
                                               C = 3 1 -1
                                               C = 0 2 -1
                                               C = 1 2 -1
                                               C = 0 3 -1
                                               C = 1 3 -1

  Comme on le voit, les chemins sont parcourus par longueur
  croissante, puis par valeur (comme un entier écrit en base p=#coté
  du polygone) lu de droit à gauche. Certains chemins générés peuvent
  mener au même polygone, comme [0 2] et [2 0] dans le cas d'un
  tore. Il y a donc 13 chemins valides, mais seulement 9 polygones
  différents. L'orientation de la surface n'a pas d'impact sur la
  sortie de la fonction. Seuls les bords en ont un.

  Pour améliorer la complexité, on utilise des variables statiques en
  supposant que les appels à la fonction se suivent, c'est-à-dire
  qu'on ne change pas à la main C[] (sinon en faisant C[0]=-1) entre
  deux appels à la fonction. La complexité amortie est en 2^O(g), où
  g=SETT.XYsurface, car pour visiter tous les environ g! chemins valides on
  énumère environ g^g chemins (compteurs en base g de taille g). En
  moyenne, cela fait donc g^g/g! ≃ e^g pour chaque appel, à des
  polynômes en g près. Comme il s'agit d'une permutation contrainte,
  on pourrait s'inspirer de l'algo de NextPermutation() qui serait
  bien plus efficace (en g! au lieu de g^g) et qui est le suivant: (il
  faudrait en fait raisonner sur les coutures plutôt que les cotés)

  1. Trouver le plus grand index i tel que C[i] < C[i+1].
     S'il n'existe pas, la dernière permutation est atteinte.
  2. Trouver le plus grand indice j tel que C[i] < C[j].
  3. Echanger C[i] avec C[j].
  4. Renverser la suite de C[i+1] jusqu'au dernier élément.

  Autres points d'améliorations:

  1. Certains chemins mêmes au même polygone, et donc il n'ont pas
     besoin d'être tous testés. Par exemple, pour le tore, [0 2] et [2
     0]. Il faudrait arriver à n'en prendre qu'un seul ou le rendre
     canonique.

  2. Certaines successions de cotés ne peuvent correspondre à un plus
     court chemin. La distance la plus grande dans un polygone inscrit
     dans un cercle de rayon 1 est 2. Cela interdit a priori des
     successions de cotés, comme la succession de trois cotés
     diamétralement opposés.

*/

  static int F[SURFACEMAX]; // F[c]=fréquence des coutures de C[]
  static int ok=0; // ok=vrai ssi le chemin courant est valide
  static int p; // p=nombre de cotés du polygone, p>=4

  int i,j,c,z;

  if((C[0]<0)||(!ok)){ // initialisation de F[]
    for(c=i=0;c<SETT.XYsurfacesize;F[c++]=0); // met tout à 0
    while(C[i]>=0) F[C[i++]/2]=1; // met des 1 pour chaque couture (suppose C valide)
    ok=1; p=2*SETT.XYsurfacesize;
  }

  for(i=0;;){

    // ici on suppose qu'on a pas réussit à incrémenter aucune des
    // valeurs d'indice < i, que F[] et ok sont à jour. On essaye
    // d'incrémenter C[i] de sorte que le nouveau coté C[i] ne soit ni
    // un bord ni corresponde à une couture déjà utilisée.

    if(C[i]<0){ // on arrive à la fin du chemin courant
      if(i==SETT.XYsurfacesize) return ok=0; // on a tout exploré
      C[i+1]=-1; // il reste à mettre à jour C[i] qui vaut ici -1
    }

    // ici on cherche le plus petit coté après C[i] (modulo p) qui
    // n'est pas un bord. On passe en revue tous les cotés possibles.
    // Il faut répéter le for(j=...) p fois si C[i]=-1, sinon p-1 fois
    // pour ne pas retomber sur C[i]. NB: on entre toujours dans le
    // for(j=...) car p>1, et à la fin de la boucle, on a toujours
    // C[i]<>c.

    c=C[i]; // c=C[i] initial
    z=1; // z=vrai si le coté trouvé est > c (sinon on est passé par 0)
    for(j=(C[i]>=0);j<p;j++){ // répète p ou p-1 fois
      C[i]++;
      if(C[i]==p) C[i]=z=0; // il faudra incrémenter C[i+1] (retenue)
      if(SETT.XYsurface[C[i]/2]) break; // on a trouvé un coté qui n'est pas un bord
    }
    if(j==p) return ok=0; // on a pas trouvé de coté valide

    // on met à jour F[] et ok car on a modifié C[i]
    if(c>=0){ // enlève la couture initiale, si elle existe
      F[c/2]--; // NB: au départ F[c/2]>0, forcément
      // met à jour ok qui peut rester constant ou passer de faux à vrai
      if(!ok){ ok=1; j=0; while(C[j]>=0) ok &= (F[C[j++]/2]<=1); }
    }
    F[C[i]/2]++; // ajoute la nouvelle couture
    ok &= (F[C[i]/2]<=1); // met à jour ok qui peut rester constant ou passer à faux

    if(z){ // on a trouvé le coté sans boucler (incrément sans retenue)
      if(ok) return 1; // on a terminé
      i=0; // on aurait du finir ici, mais ok=0, donc on recommence
    }else i++; // on a trouvé un coté mais il y a eut une retenue (-> i+1)
  }

}


double surface_geodesic(point u,point v,int *C)
{
  u.x=v.x=C[0]; // pour éviter le Warning à la compilation
  return -1;
}


point surface_image(point u,int *C)
/*
  Donne les coordonnées du point u(C) correspondant à la copie de u en
  suivant le chemin C dans l'arbre des polygones. C est une suite
  d'entiers terminée par -1 et supposé valide. En particulier elle ne
  contient aucun coté qui est un bord. L'algorithme est en complexité
  O(|C|).

  Algorithme: On se déplace de polygone en polygone suivant le chemin
  C en construisant le chemin décrit par les centres. Le polygone
  courant est repéré par trois éléments:

    (1) son centre (x,y);
    (2) son décalage d (d=numéro de coté du polygone le + à droit);
    (3) son orientation s (s=1 pour le sens direct, s=-1 sinon).

  Au départ, x=y=0, d=0, et s=1. L'objectif est donc de mettre à jour
  le centre, le décalage et l'orientation pour le polygone voisin en
  traversant le coté i. Une fois le polygone final calculé (centre,
  décalage, orientation), on calcule les coordonnées de v dans ce
  polygone là. Pour cela on effectue une rotation dont l'angle dépend
  du décalage d et dont le sens (direct ou non) dépend de
  l'orientation s.

  Pour trouver de numéro de secteur j correspondant au coté de numéro
  i, c'est-à-dire l'entier j de [0,2p[ tel que le coté i est la corde
  du cône d'angle compris entre j*2𝜋/p et (j+1)*2𝜋/p, il suffit
  d'échanger les deux derniers bits de i:

                         coté    T   secteur

                         ...00  <->  ...00
                         ...01  <->  ...10
                         ...10  <->  ...01
                         ...11  <->  ...11

  Et bien sûr la même transformation, notée T, permet de passer du
  numéro de secteur j au numéro de coté i. On a donc i=T(T(i)).
  L'échange des deux derniers bits de la variable i peut se faire
  ainsi:

     Méthode 1: b=i&3; j=i+(b==1)-(b==2);
     Méthode 2: int const T[]={0,-1,1,0}; j=i+T[i&3];

  Pour calculer le nouveau décalage d' du polygone P' voisin par le
  coté i d'un polygone P de décalage courant d et d'orientation s, on
  peut faire ainsi. On imagine qu'on se déplasse du centre de P au
  centre de P' en traversant le coté i de P. On arrive alors par le
  coté i'=i^1 de P'. Si j est un numéro de secteur, on note opp(j) le
  numéro de secteur opposé à j. Il ne dépend pas de l'orientation.
  Bien sûr on a opp(j)=(j+p/2)%p où p est le nombre de cotés des
  polygones. Le secteur correspondant à d' vaut alors:

          ( opp(T(i')) + T(d)-T(i) + p/2 )%p  si s'=s
          ( opp(T(i')) + T(i)-T(d) + p/2 )%p  sinon

  Pour les décalages (d), on a donc a priori intérêt à travailler avec
  les numéros de secteur plutôt que les numéros de coté.
*/
{
  static int const T[]={0,-1,1,0}; // transformation coté <-> secteur
  int const p=2*SETT.XYsurfacesize; // p=nombre de coté du polygone
  double const a0=M_2PI/p; // a0=angle du segment reliant deux centres de polygones voisins
  double const r0=2*cos(a0/2); // r0=distance entre deux centres de polygones voisins

  double a;
  int t,j,i;

  // configuration du polygone courant
  double x=0,y=0; // x,y=position du centre
  int d=0; // d=numéro de coté vertical le plus à droite
  int s=1; // s=orientation

  // calcule la position du centre du polygone déterminé par le chemin C
  for(t=0;C[t]>=0;t++){ // pour chaque coté C[t]
    i=C[t]; // i=coté courant
    j=i+T[i&3]; // j=numéro de secteur
    a=s*a0*(j-d); // a=angle du segment reliant le centre courant au prochain
    x += r0*cos(a);
    y += r0*sin(a);
    s *= -SETT.XYsurface[t];
    // A FINIR: mise à jour de d ? (voir plus haut)
  }

  // A FINIR: il reste à ajouter le point v au polygone final
  point v={x,y};
  u.x += x;
  u.y += y;
  return v;
}


int sgabriel(query* const Q)
/*
  Graphe de Gabriel défini sur une surface, elle-même définie par
  l'option -xy surface. En partie codée par Louis Démoulins
  (stagiaire de Licence 2 en juin/juillet 2016).
*/
{
  if(SETT.XYsurfacesize==0) return gabriel(Q);
  // ici genre>0

  switch(Q->code){

  case QUERY_END:
  case QUERY_INIT:
    return gabriel(Q);

  case QUERY_DOT:
    USERDOT.adj=sgabriel;
    return 0;

  case QUERY_ADJ:;
    int const n=Q->param[0];
    double const dmax=Norme_dxy(2,2); // distance max dans la surface [-1,-1]x[+1,+1]
    const point pi={Q->xpos[Q->i],Q->ypos[Q->i]}; // pi=point i
    const point pj={Q->xpos[Q->j],Q->ypos[Q->j]}; // pj=point j

    //USERDOT.i=i;
    //USERDOT.j=j;

    NALLOC(int,cj,SETT.XYsurfacesize+1);
    NALLOC(int,cz,SETT.XYsurfacesize+1);

    double dz,d; // distances
    double r; // r=distance entre milieu m de pi-pj et pi
    point m,pz;
    int z;
    cj[0]=-1; // cj=chemin pour la copie de pj

    do{ // pour toutes les copies cj de j faire:
      z=0; // il faut définir z à cause du "continue"
      if(surface_geodesic(pi,pj,cj)<0) continue; // la géodésique n'existe pas
      m=surface_image(pj,cj); // m=pj(cj)
      m.x=(m.x+pi.x)/2, m.y=(m.y+pi.y)/2; // m=milieu entre pi et pj(cj)
      r=Norme_dxy(fabs(m.x-Q->xpos[Q->i]),fabs(m.y-Q->ypos[Q->i])); // r=distance(pi,m)
      // il faut vérifier qu'aucun sommet est dans le disque de rayon r autour de m
      for(;z<n;z++){ // NB: ici z=0
        if(z==Q->j) continue;
        // cherche la copie de z la plus proche de m
        pz.x=Q->xpos[z], pz.y=Q->ypos[z]; // pz=point d'indice z, cz=chemin de z
        cz[0]=-1; // cz=chemin pour le copie de pz
        dz=dmax; // dz=distance entre le meilleur z et m
        do{
          d=surface_geodesic(m,pz,cz);
          if(d>=0) dz=min(dz,d); // met à jour la distance
        }while(surface_next(cz));
        if(dz<r) break; // pz est dans le disque -> on sort du for(z=...) avec z<n
      }
    }while((z<n)&&(surface_next(cj))); // si z<n, il faut essayer une autre copie de pj

    // ici:
    // z=n (-> 1, car il y a aucun point dans le disque de rayon r)
    // z<n (-> 0, un des points est dans le disque)

    free(cz), free(cj);
    RET_a((z==n));
  }

  return 1;
}


int mst(query* const Q)
/*
  Utilise load().
  Génère directement un graphe Q->G (qui est l'arbre T).

  Algorithme pour calculer l'arbre T (=Q->G):
   1. remplir puis trier le tableau d'arêtes du graphe complet
   2. répéter pour chaque arête u-v, mais pas plus de n-1 fois:
      si u-v ne forme pas un cycle dans T (<=> u,v dans des composantes différentes)
      alors ajouter u-v au graphe T.

  On final, l'algorithme d'initialisation est en temps O(n^2*log(n)) à
  cause du tri, et en espace O(n^2) à cause du graphe qu'on
  remplit. On pourrait optimiser cette étape de remplissage, mais cela
  reste au moins en n^2*log(n) à cause du tri.
*/
{
  switch(Q->code){

  case QUERY_ADJ:
  case QUERY_GRAPH:
    return load(Q);

  case QUERY_END:
    return free_pos(Q)||load(Q);

  case QUERY_INIT:;
    int n=Q->param[0];
    SET_n(n);
    InitXY(Q); // génère les points

    NALLOC(edge,E,n*(n-1)/2); // tableau d'arêtes
    int x,y,t=0;

    for(Q->i=0;Q->i<n;Q->i++) // remplit E[]
      for(Q->j=Q->i+1;Q->j<n;Q->j++,t++){
        E[t].u=Q->i;
        E[t].v=Q->j;
        E[t].w=dist_ij(Q);
      }
    QSORT(E,t,fcmp_edge); // trie les arêtes de E[] suivant leur poids

    NALLOCZ(int,parent,n,_i); // pour UNION-FIND
    NALLOCZ(int,rang,n,0);

    Q->G=new_fullgraph(n); // graphe complet avec G->d[u]=0 pour ADD_EDGE
    n--; // = nombre d'arêtes qui restent à ajouter à T
    t=0; // indice dans E

    while(n){ // tantqu'il reste une arête à ajouter
      x=UF_Find(E[t].u,parent);
      y=UF_Find(E[t].v,parent);
      if(x!=y){
        UF_Union(x,y,parent,rang);
        ADD_EDGE(Q->G,E[t].u,E[t].v); // ajoute u-v et met à jour la taille des listes
        n--;
      }
      t++;
    }

    // libère les tableaux
    free(parent);
    free(rang);
    free(E);
    GraphRealloc(Q->G,Q->G->d);

    return 0;
  }

  return 1;
}


int pat(query* const Q)
/*
  Graphe issu du jeu de Pat Morin. Un sommet correspond à un sommet
  (x,y) d'une des k grilles. On suppose que i<j, ce qui revient à dire
  que la grille de i est placée avant ou est égale à celle de j.

  Exemple: p=q=3 et k=4

  06 07 08  15 16 17  24 25 26  33 34 35
  03 04 05  12 13 14  21 22 23  30 31 32
  00 01 02  09 10 11  18 19 20  27 28 29

  Grille 0  Grille 1  Grille 2  Grille 3

*/
{
  int const p=Q->param[0];
  int const q=Q->param[1];
  int const r=Q->param[2]; // r=round
  int const pq=p*q;

  switch(Q->code){

  case QUERY_END:
    return free_pos(Q);

  case QUERY_INIT:
    SET_n(pq*r);
    if((p<=0)||(q<=0)||(r<=0)) RET_n(0);

    /* Détermine les coordonnées des points pour en controler le
       dessin. Les grilles sont placées à des hauteurs de plus en plus
       grandes pour "voir" les arêtes. Au départ (z=0), la première
       grille est mise à une hauteur 0, puis à une hauteur 1, puis à
       une hauteur 3, puis à une hauteur 6, etc. La hauteur de la
       grille pour z quelconque est z(z+1)/2. En fait, on utilise
       z*(z+1)/2.5 pour une meilleure lisibilité. */

    ALLOC(Q->xpos,Q->n);
    ALLOC(Q->ypos,Q->n);
    int u,x,y,z;
    double h;

    for(u=0;u<Q->n;u++){// pour tous les sommets, faire:
      z=u/(pq);      // z=grille
      x=u%p;         // x=colonne
      y=(u%(pq))/p;  // y=ligne
      h=z*(z+1)/2.5; // h=décalage vers le haut de la grille z
      Q->xpos[u]=(double)(x+z*p)/(double)max(p,q);
      Q->ypos[u]=(double)(y+h*q)/(double)max(p,q);
    }

    SETT.XYtype=XY_USER; // coordonnées fixées par l'utilisateur
    return InitXY(Q); // pour les options -xy noise/scale ...

  case QUERY_ADJ:;
    // z=grille
    int const zi = Q->i/pq;
    int const zj = Q->j/pq;

    /* ici: zi<=zj car i<j */

    // x=colonne
    int const xi = Q->i%p;
    int const xj = Q->j%p;

    // y=ligne
    int const yi = (Q->i%pq)/p;
    int const yj = (Q->j%pq)/p;

    if(zj==zi) RET_a( ((xj>=xi)&&(yj<=yi)) || ((xj<=xi)&&(yj>=yi)) );
    /* ici: zj>zi */

    RET_a( ((xj>=xi)&&(yj==yi)) || ((xj==xi)&&(yj>=yi)) );
  }

  return 1;
}


int uno(query* const Q)
/*
  Utilise Q->xpos,Q->ypos pour les coordonnées.
*/
{
  switch(Q->code){

  case QUERY_END:
    return free_pos(Q);

  case QUERY_INIT:
    SET_n(Q->param[0]);
    int const p=Q->param[1];
    int const q=Q->param[2];
    if((p<=0)||(q<=0)) RET_n(0);
    ALLOC(Q->xpos,Q->n);
    ALLOC(Q->ypos,Q->n);

    for(int u=0;u<Q->n;u++){ // inverse (x,y) <-> (j,i)
      Q->xpos[u]=randomu(q);
      Q->ypos[u]=randomu(p);
    }

    SETT.XYtype=XY_USER; // coordonnées fixées par l'utilisateur
    return InitXY(Q); // pour les options -xy noise/scale ...

  case QUERY_ADJ:
    RET_a((Q->xpos[Q->i]==Q->xpos[Q->j])||(Q->ypos[Q->i]==Q->ypos[Q->j]));
  }

  return 1;
}


int unok(query* const Q)
/*
  Tout comme uno() sauf pour QUERY_INIT. Important: Les paramètres ne
  servent que pour QUERY_INIT.
*/
{
  if(Q->code==QUERY_INIT){
    SET_n(Q->param[0]);
    int const p=Q->param[1];
    int const q=Q->param[2];
    int const kp=(Q->param[3]<0)?p:Q->param[3];
    int const kq=(Q->param[4]<0)?q:Q->param[4];
    if((p<1)||(q<1)||(kp<1)||(kq<1)||(Q->n>min(p*kp,q*kq))) RET_n(0);

    ALLOC(Q->xpos,Q->n);
    ALLOC(Q->ypos,Q->n);

    NALLOC2Z(int,G,p,q,0); // G[i][j]=1 ssi on a mis un sommet en (i,j)
    NALLOCZ(int,A,p,0);    // A[i]=nombre de sommets de G placés dans la ligne i
    NALLOCZ(int,B,q,0);    // B[j]=nombre de sommets de G placés dans la colonne j
    int u,z,c,i,j,t;

    /* Principe:

       Soit z le nombre de cases libres où l'on peut placer un point,
       c'est-à-dire telles que G[i][j]=0, A[i]<kp et B[j]<kq. On
       choisit une des z cases libres avec c=randomu(z), puis on
       parcourt la grille, et quand la case libre numéro c arrive on y
       met un nouveau sommet (i,j), et on met à jour z. Pour la mise à
       jour on vérifie lorsque la ligne ou la colonne devient saturée
       en comptant les cases libres sur la croix de centre (i,j). La
       complexité en temps en environ npq/4 (en moyenne le point
       aléatoire se situe en p*q/2 et la somme (n-i)*p*q/2 donne du
       n*p*q/4).

       On optimise cet algorithme en commençant d'abord par un
       exécuter un algorithme à rejets, qui ne nécessite pas le
       parcours de toute la grille. Il est rapide au début puis va
       ralentir en fonction de la densité des cases libres de la
       grille et des rejets qui se produisent. On estime alors le
       temps dépensé par cet algorithme depuis le départ (t1) et celui
       restant si l'on continuait par l'algorithme classique (t2).
       Tant que t1<t2 on applique l'algorithme à rejets. Ensuite on
       change pour l'algorithme classique.
    */

    // partie commune aux deux algorithmes: ajoût du point(i,j) dans
    // la grille avec la mise à jour des positions Q->xpos (=j), Q->ypos
    // (=i), de z, des vecteurs A et B. Les instructions I1 et I2
    // servent à la mise à jour de l'estimation du temps pour
    // l'algorithme à rejet (non utilisé pour l'algorithme classique).
#define UPDATE(I1,I2)                                                   \
    do{                                                                 \
      G[i][j]=1,z--;                                                    \
      A[i]++; if(A[i]==kp){ I1; for(t=0;t<q;t++) z -= (B[t]<kq)&&(G[i][t]==0); } \
      B[j]++; if(B[j]==kq){ I2; for(t=0;t<p;t++) z -= (A[t]<kp)&&(G[t][j]==0); } \
      Q->xpos[u]=j,Q->ypos[u]=i;                                        \
    }while(0)

    u=0;           // u=nombre de sommets déjà tirés
    z=c=p*q;       // z=nombre de cases encore libres
    c/=4;          // c=temps moyen/sommet du temps de l'algo classique
    int t1=0;      // t1=temps dépensé par l'algo à rejet
    int t2=Q->n*c; // t2=temps estimé restant pour l'algo classique

    // Algorithme à rejets
    do{
      i=randomu(kp);
      j=randomu(kq);
      if((A[i]<kp)&&(B[j]<kq)&&(G[i][j]==0)){
        UPDATE(t1+=q,t1+=p);
        u++; if(u==Q->n) break;
        t2 -= c; // le temps de l'algo classique diminue
      }
    }while(t1++<t2);

    // Algorithme classique
    for(;u<Q->n;u++){
      c=randomu(z); // c=numéro de case libre aléatoire uniforme parmi les libres
      for(i=0;i<p;i++){
        if(A[i]<kp) // sinon aucune case libre dans cette ligne
          for(j=0;j<q;j++)
            if((B[j]<kq)&&(G[i][j]==0)){
              if(c==0){ // on a trouvé la case libre aléatoire
                UPDATE(,);
                i=j=p+q; // termine les deux for()
              }else c--; // attend de trouver la case libre c
            }
      }
    }
#undef UPDATE

    free(G); // /!\ alloué par ALLOC2
    free(A);
    free(B);
    SETT.XYtype=XY_USER; // coordonnées fixées par l'utilisateur
    return InitXY(Q); // pour les options -xy noise/scale ...
  }

  return uno(Q);
}


/*
  Pour le débuggage de wpsl(). Affiche tous les coins et les blocs et
  vérifient la cohérence.
*/
#define wpsl_DEBUG                                                      \
  do{                                                                   \
    int e,u,v,i,j,c1,c2,s0,s1;                                          \
    string s="/!\\ impossible /!\\";                                    \
    printf("COINS: %i\n",zn);                                           \
    for(u=e=0;u<zn;u++){                                                \
      printf("%i. (%i,%i) ",u,Z[u].d[0],Z[u].d[1]);                     \
      for(i=k=e=0;i<4;i++){                                             \
        if(Z[u].B[i]) printf("%i ",(int)(Z[u].B[i]-T));                 \
        else printf("N "),e++;                                          \
      }                                                                 \
      if(e==4) printf("%s\n",s);                                        \
      PRINTN;                                                           \
      for(v=u+1,e=1;v<zn;v++)                                           \
        e=e&&((Z[u].d[0]!=Z[v].d[0])||(Z[u].d[1]!=Z[v].d[1]));          \
      if(e==0) printf("%s\n",s);                                        \
      for(i=j=0;i<4;i++){                                               \
        if(Z[u].B[i]==NULL) continue;                                   \
        j=1-j;e=0;                                                      \
        if(i==0) s0=+1,s1=+1;                                           \
        if(i==1) s0=-1,s1=+1;                                           \
        if(i==2) s0=-1,s1=-1;                                           \
        if(i==3) s0=+1,s1=-1;                                           \
        if(s0*Z[u].B[i]->C[i]->d[0]>=s0*Z[u].d[0]) e=1;                 \
        if(s1*Z[u].B[i]->C[i]->d[1]>=s1*Z[u].d[1]) e=2;                 \
        if(!( ((s0*Z[u].B[i]->C[i^2]->d[0]>=s0*Z[u].d[0])&&             \
               (Z[u].B[i]->C[i^2]->d[1]==Z[u].d[1]))||                  \
              ((s1*Z[u].B[i]->C[i^2]->d[1]>=s1*Z[u].d[1])&&             \
               (Z[u].B[i]->C[i^2]->d[0]==Z[u].d[0])) )) e=3;            \
        if(s1*Z[u].B[i]->C[i^2]->d[1-j]<s1*Z[u].d[1-j]) e=4;            \
        if(e) printf("i=%i, j=%i, e=%i: %s\n",i,j,e,s);                 \
      }                                                                 \
    }                                                                   \
    printf("BLOCS: %i\n",tn);                                           \
    for(u=0;u<tn;u++){                                                  \
      printf("%i. sum=%lu ",u,T[u].sum);                                \
      printf("left=");                                                  \
      if(T[u].left) printf("%i ", (int)(T[u].left-T));                  \
      else printf("N ");                                                \
      printf("right=");                                                 \
      if(T[u].right) printf("%i ",(int)(T[u].right-T));                 \
      else printf("N ");                                                \
      for(i=0,e=1,j=1;i<4;i++,j=1-j){                                   \
        if(T[u].C[i]==NULL){ printf("N "),e=0;continue; }               \
        printf("(%i,%i) ",T[u].C[i]->d[0],T[u].C[i]->d[1]);             \
        c1=(i+1)&3, c2=(i+2)&3; if(i%3) SWAP(c1,c2);                    \
        e=e&&(T[u].C[c1]->d[j]<T[u].C[c2]->d[j]);                       \
        e=e&&(T[u].C[c1]->d[1-j]==T[u].C[c2]->d[1-j]);                  \
      }                                                                 \
      PRINTN;                                                           \
      if(e==0) printf("%s\n",s);                                        \
    }                                                                   \
  }while(0)


/* Structure "bloc" pour wpsl():

   Un bloc est défini par ses 4 coins, qui sont des points de la
   grille pxq. Ci-dessous un bloc qui a été subdivisé deux fois: au
   point 1, puis au point 2. La surface ou l'aire du bloc (=nombre de
   cases), avant subdivision, est de 12=3x4. Le bloc ne contient que
   2x3=6 points internes. Une fois le point 1 choisi, il ne reste pour
   que 2 possibilités pour le point 2. Si le bloc est dans une grille
   pxq, sa largeur sera dx=q-1, sa hauteur dy=p-1 et sa surface
   dx*dy. Le coin de coordonnées minimum du bloc est noté C[0] (point
   en bas à gauche). Les autres coins C[1..3] sont obtenus en tournant
   dans le sens direct ce qui permet de passer au suivant simplement
   (+1 mod 4). À cause de la symétrie des axes, et pour simplifier
   l'implémentation, les axes X et Y sont codés plutôt par un tableau
   de dimensions: d[0] pour X, et d[1] pour Y.

          ^ Y=d[1]           C[3]─────C[2]
          │                    │●│●|●|●│
          │                    │─2───│-│
          │                    │●│●│●│●│
          │                    │─────1─│
          │       X=d[0]       │●|●|●│●│
        (0,0)───────>            C[0]─────C[1]

*/
typedef struct _wpsl_bloc{
  long sum; // somme des aires des blocs "avant" (selon un DFS)
  struct _wpsl_coin *C[4]; // coins définissant le bord du bloc (4 pointeurs)
  struct _wpsl_bloc *left,*right; // fils gauche et fils droit
} wpsl_bloc;


/* Structure "coin" pour wpsl():

  Un "coin" c est un point (x,y) de la grille qui est indicent à
  quatres blocs B[0..3] numérotés ainsi:

          ^ Y=d[1]                 │
          │        	       B[3]│B[2]
          │                  ──────c──────
          │       X=d[0]       B[0]│B[1]
        (0,0)───────>              │

  Comme précédemment pour la structure de bloc, le bloc B[0] du coin c
  est celui de coordonnées minimum (en bas à gauche) et les autres en
  tournant vers la droite ce qui permet de passer le l'un à l'autre
  simplement (+1 mod 4). Si un bloc n'existe pas il vaut NULL. Cela
  arrive pour les points du bord de la grille pxq. Il est possible que
  deux blocs B[i] et B[i+1] soient identiques. Par exemple:

                            b4 │b────
                           ────a│
                            b7 ││
                           ────c│ b5
                            b6 ││
                           ────dd────

  Les 4 coins de c sont:          On a aussi:
  - le bloc B[0] de c est b6      - le bloc C[2] de d est b5
  - le bloc B[1] de c est b5      - le coin C[2] de b6 est c
  - le bloc B[2] de c est b5      - le coin C[1] de b7 est c
  - le bloc B[3] de c est b7      - le bloc C[3] de d est b6
*/
typedef struct _wpsl_coin{
  int d[2];        // coordonnées du coin (=point de la grille)
  wpsl_bloc *B[4]; // blocs incidents (4 pointeurs)
} wpsl_coin;


int wpsl(query* const Q)
/*
  Utilise Q->rep[u][0..3] pour la représentation implicite: seulement
  deux pères pour le cas standard, et 4 pour le dual.

  Utilise un paramètre caché Q->param[3] permettant de gérer toutes
  les variantes de wpsl (8 au total) grâce aux 3 derniers bits.

    bit-0: dual ou pas
    bit-1: uniforme ou pas
    bit-2: dissection ou pas

  Notes:

  Le premier point a pas mal de chance de tomber sur un bord.  Par
  exemple, ./gengraph wpsl 1 9 9 -dot scale 0.1 -xy grid 9 -visu
  permet de voir qu'il y a 49 possibilités dont 24 points sur le bord,
  soit 50% environ. De manière générale, il y a pas loin de 50% de
  chance de tomber à une distance < (1/8)*p du bord pour une grille
  carrée p x p.

  Pour le dual, il est possible d'obtenir un graphe 4-régulier (donc
  4-dégénéré qui n'est pas 3-dégénéré) comme ci-dessous. Mais je ne
  sais pas si 5-dégénéré peut arriver. Il faudrait voir si l'icosaèdre
  5-régulier peut être réalisé. En tout cas K_4 ne peut pas être
  généré, mais une subdivision si.

                         +───────────+
                         │           │
                         +──+──+──+──+
                         │  │  │  │  │
                         │  +──+──+  │
                         │  │  │  │  │
                         +──+──+──+──+
                         │           │
                         +───────────+

  Principe de la construction:

  On utilise les structures de "blocs" et de "coins" (voir au
  dessus). Un bloc est définis par ses 4 coins (points de la grille),
  et un coin est un point de la grille ainsi que 4 blocs incidents à
  ce point. Le cas général et le cas de la dissection (diss=1) sont
  traités similairement. On construit, à l'initialisation, un tableau
  de blocs et la liste de coins associés. Et une fois construit, on en
  déduit une représentation implicite du graphe qui est soit une
  2-orientation ou 4-orientation pour le dual.

  Les blocs sont organisés selon un arbre binaire pour accélérer la
  création de nouveaux blocs qui revient à faire une recherche
  (binaire) dans cet arbre. L'arbre, dont les noeuds sont les blocs,
  est implémenté par un simple tableau de blocs car on connait leurs
  nombres: c'est au maximum 3n+1 pour le cas général et n+1 si
  diss=1. Le premier bloc du tableau doit toujours être la racine de
  l'arbre. L'aire d'un bloc est le nombre de cases qu'il contient, ce
  qui est différent du nombre de points de la grille qu'il contient.

  La remarque importante est que lorsqu'on subdivise un bloc en
  sous-blocs, la somme des aires des sous-blocs reste égale à celle du
  bloc. (Attention! ici l'aire d'un bloc doit être défini comme le
  nombre de cases qu'il contient et non pas le nombre de points de la
  grille.) Donc en remplaçant l'ancien bloc par les nouveaux, on ne
  change pas la somme totale des aires des noeuds "avant" et des
  noeuds "après", "avant" et "après" se référant à un DFS de l'arbre
  (cf. le champs "sum"). En choisissant un entier aléatoire
  r∈[0,dx*dy[, il suffit d'effectuer une recherche binaire dans
  l'arbre pour trouver le bloc B tq r∈[B.sum, B.sum+aire(B)[. La
  propriété de somme constante n'est pas vraie si, au lieu du nombre
  de cases (=l'aire), on considère le nombre de points internes de la
  grille qu'il contient. La subdivision ne garde pas constant ce
  nombre, et donc ne permet pas de faire une recherche efficace.

  Le coût de subdivision est proportionnel à la hauteur de l'arbre,
  soit O(logn) en moyenne ce qui correspond aussi au nombre de
  subvisisions d'un même bloc. En effet, lorsqu'on remplace un bloc
  par ses 4 sous-blocs la hauteur de l'arbre n'augmente que d'une
  unité, et la subdivision a autant de chance de se faire à droit qu'à
  gauche de la racine (en fait c'est pas exactement 1/2, mais une
  probabilité constante >0).

  L'aire des blocs peut être représentée par un intervalle dont la
  longueur est proportionnelle à l'aire. À chaque moment, la somme des
  longueurs des blocs de l'arbre fait S=dx*dy. Dans l'exemple
  ci-dessous, les noeuds L,B,R forment une partition de
  [0,S[. Lorsqu'on subdivise B en sous-blocs b0,b1,b2,b3, on remplace
  le noeud B par le sous-arbre b0,b1,b2,b3 de sorte à ne pas changer
  la somme des aires des fils à gauche, b0 prenant la place de
  B. L'ordre relatif des sous-blocs n'a pas vraiment d'importance, et
  on pourrait optimiser l'ordre de façon à équilibrer l'arbre.

  Exemple de subdivision d'un bloc B en sous-blocs b0,b1,b2,b3.  Les
  fils avant et après selon le DFS se voient en projettant leurs
  intervalles sur horizontale.

                     /                               /
              [─────B─────[                        [b0[
               /         \                         /  \__
              /           \                     [b1[     [b2[
             /             \                    /        /  \
          [─L─[           [─R─[             [─L─[     [b3[  [─R─[

      [───[───[───────────[───[───[     [───[───[──[──[──[──[───[───[
       0                         S       0                         S

  Chaque bloc maintient ces 4 coins le définissant (points de la
  grille du bord du bloc), notés C[0..3] en tournant autour de lui. En
  parallèle on maintenant un tableau Z de tous les coins rencontrés.
  Chaque coin maintient aussi ses 4 blocs incidents notés B[0..3] en
  tournant de lui. En jouant sur les coins d'un bloc et les blocs d'un
  coin, on peut déterminer tous les points qui sont sur le bord d'un
  bloc, et aussi les blocs voisins d'un bloc donnés.

                            +────++──────+
                            │ b7 ││   │  │
                            │    ││───X──│
                            +────+│   │  │
                            │ b6 ││ b5│  │
                            +────++──────+

  Ci-dessus, trois blocs b5,b6,b7 avant la subdivision de b5 au point
  interne X de la grille. Les coins des blocs sont réunis dans le
  tableau Z, ce qui évite les duplicats. Par exemple, le coin C[3] de
  b5 est le même que le coin C[2] de b7. Pour savoir si les coins
  crées par le point X sont nouveaux, il faut vérifier les coins des
  blocs adjacents à b5. Cela peut se faire grâce au tableau Z. Le coût
  de cette vérification est en O(deg(b5)), le degré de b5 dans le
  dual. Sur tous les blocs, cela se somme donc en O(n*h) où h=O(logn)
  est la hauteur finale de l'arbre.

  Amélioration: subdiviser les blocs jusqu'à ce qu'on ne puisse
  plus, mais en temps O(nlogn), comme expliqué ci-dessous.

  Au lieu de répéter n fois la subdivision, on pourrait boucler
  jusqu'à créer n subdivisions, bien sûr à condition que le nombre de
  points internes du découpage courant le permette. Mais trouver la
  dernière subdivision pourrait prendre un temps O(n^2) par un
  algorithme à rejet simple (pour trouver le dernier point interne!),
  soit O(n^3) au total. On peut faire en temps O(nlogn) en moyenne
  avec un nombre d'étapes en O(n) en moyenne, même si on souhaite
  subdiviser complètement la grille pxq.

  Chaque bloc B maintient un poids B->weight qui au départ vaut le
  nombre de points internes à B ainsi que B->sum qui est la somme des
  B->weight des fils avant B dans T. Donc B->sum ne correspond plus à
  une surface, mais on va s'arranger pour garder ces valeurs
  constantes, même si c'est incorrect. On mesure le taux d'incohérence
  par deux nombres: SP(T) qui est la somme des points internes dans T
  et SW(T) qui est la plus grande valeur B->sum+B->weight.

  Au départ, lorsqu'il n'y a qu'un bloc, SP(T)=SW(T).  Lorsqu'on
  subdivise un bloc B en b[0]..b[3], on met à jour facilement SP(T),
  qui devient < SW(T), mais on ne touche pas aux champs ->sum sauf
  pour b[0]..b[3]. Donc SW(T) reste constant. On répartit B->weight en
  b[i]->weight de sorte à garder la somme des b[i]->weight constante à
  B->weight et à respecter le proportion du nombre de points internes
  dans chaque b[i]. On met aussi à jour b[i]->sum en accord avec les
  b[i]->weight. La probabilité de choisir un bloc B est donc
  proportionnel à B->weight car on tire un nombre dans [0,SW(T)[. Si
  SW(T)/2 < SP(T) <= SW(T) alors la probabilité de tomber sur un bloc
  qui ne peut pas être subdivisé est 1 - (SW(T)/SP(T)) <= 1/2.

  Si SP(T) <= SW(T), alors on met à jour B->weight et B->sum de tous
  les blocs B de T ce qui va coûter O(|T|) (comment?). SW(T) et SP(T)
  sont également mise à jour, et bien sûr on a alors SW(T)=SP(T). Les
  blocs B non-subdivisables vont recevoir B->weight=0 si bien qu'ils
  ne pourront être choisi dans la recherche dans T. Bien sûr il faut
  stopper les subdivisions si jamais SP(T)=0. Le temps de recherche
  est toujours en O(logn) en moyenne. (Certes il y a des blocs de
  poids nuls, mais un bloc ne peut être subdivisé plus de logn fois en
  moyenne.) Ainsi, la probabilité de choisir un bloc de T qui ne peut
  être subdivisé redescend alors à 0, et va augmenter progressivement
  jusqu'à 1/2. Le nombre d'étapes sera donc O(logn) même si SW(T) est
  très petit.

  On remarque qu'il ne peut avoir que O(log(pq)) mises à jour car, à
  chaque mise à jour de T, SP(T) est divisé par deux, et au départ
  SP(T)<pq. En fait, si pq>n^2, alors on ne fera pas de mise à jour
  puisqu'il faudrait choisir deux valeurs (sur les n essais
  aléatoires) de [0,pq[ à distance < n < sqrt(pq) pour obtenir un bloc
  non-subdivisable. Donc pq <= n^2 et log(pq) = O(logn). En fait, si
  l'une des dimensions est très petite (et l'autre >n^2), on va
  effectuer log(min{p,q}) mise à jour. Dans tous les cas, on a log(pq)
  = O(logn).
*/
{
  switch(Q->code){

  case QUERY_END:
    free_graph(Q->G); Q->G=NULL;
    return free_rep(Q)||free_pos(Q);

  case QUERY_ADJ:
    return adjacency_rep(Q);

  case QUERY_GRAPH:
    return graph_rep(Q);

  case QUERY_INIT:;
    int const dx=Q->param[2]-1; // = largeur de la grille (en #cases)
    int const dy=Q->param[1]-1; // = hauteur de la grille (en #cases)
    int n=Q->param[0]; // = nombre d'étapes
    if((dx<1)||(dy<1)||(n<0)) Erreur(6); // paramètre incorrect
    int const dual=((Q->param[3]&1)>0); // dual (=1) ou pas
    int const unif=((Q->param[3]&2)>0); // uniforme (=1) ou pas (surface)
    int const diss=((Q->param[3]&4)>0); // dissection (=1) ou pas (croix)

    NALLOC(wpsl_bloc,T,(3-2*diss)*n+1); // tableau d'au plus 3n+1 ou n+1 blocs
    NALLOC(wpsl_coin,Z,(5-3*diss)*n+4); // tableau d'au plus 5n+4 ou 2n+4 coins
    int i,j,k,rx,ry,bx,by,u;
    long r;

    // initialisation du 1er bloc et de ses 4 coins
    //
    //          C[3]────C[2]
    //            │      │
    //            │ T[0] │
    //            │      │
    //          C[0]────C[1]
    //
    int tn=1; // tn = nombre de blocs dans T
    int zn=4; // zn = nombre de coins dans Z
    T->sum=0; // somme des aires des blocs avant
    T->left=T->right=NULL; // au départ, ni fils gauche et ni fils droit
    for(i=0;i<4;i++) T->C[i]=Z+i; // NB: "T->" = "T[0]."
    for(i=0;i<4;i++) for(j=0;j<4;j++) Z[i].B[j]=NULL;
    Z[0].d[0]=0,  Z[0].d[1]=0,  Z[0].B[2]=T;
    Z[1].d[0]=dx, Z[1].d[1]=0,  Z[1].B[3]=T;
    Z[2].d[0]=dx, Z[2].d[1]=dy, Z[2].B[0]=T;
    Z[3].d[0]=0,  Z[3].d[1]=dy, Z[3].B[1]=T;

    long const S=(long)dx*dy; // S = aire totale de la grille, (long) est important
    wpsl_bloc *B;
    wpsl_coin *C;

/* largeur (i=0) ou hauteur (i=1) du bloc B */
#define DELTA(i,B) ((B)->C[2]->d[i] - (B)->C[0]->d[i])
#define SURFACE(B) ((long)DELTA(0,B)*(long)DELTA(1,B))

    ////////////////////
    // répéter n fois //
    ////////////////////

    for(;n--;){

      DEBUG(PRINT(n);wpsl_DEBUG;PAUSE;);

      // choisit un bloc B dans T
      if(unif) B=T+randomu(tn); // tirage uniforme dans T
      else{ // tirage suivant la surface des blocs dans T
        r=randomu(S); // tire une case aléatoire de la grille (sur 62 bits)
        for(B=T;;){ // cherche dans T le bloc B contenant r
          if(r<B->sum){ B=B->left; continue; }
          if(r<B->sum+SURFACE(B)) break; // B est trouvé !
          B=B->right;
        }
      }

      // tire un point (rx,ry) de la grille interne au bloc B. Si
      // diss=1, (rx,ry) est sur le bord 2 ou 3. Ce point (rx,ry) sera
      // le coin c[4].
      bx=DELTA(0,B); // bx = largeur de B
      by=DELTA(1,B); // by = hauteur de B
      if(bx<2&&by<2) continue; // aucun sous-bloc crée dans ce cas

      C=B->C[0]; // C = coin C[0] de B
      rx=C->d[0], ry=C->d[1]; // par défaut (rx,ry)=coin C[0] de B
      if(diss){ // coupe en deux B
        k=(by<2)||((bx>1)&&(unif?RANDbit:(int)randomu(bx+by)<bx)); // k = sens de la coupe
        if(k) rx += 1+randomu(bx-1); // k=1 -> coupe X (vertical)
        else  ry += 1+randomu(by-1); // k=0 -> coupe Y (horizontal)
      }else{ // coupe en quatre B
        if(bx<2||by<2) continue; // aucun sous-bloc crée dans ce cas
        rx += 1+randomu(bx-1); // rx∈[C->d[0]+1,C->d[0]+bx[
        ry += 1+randomu(by-1); // ry∈[C->d[1]+1,C->d[1]+by[
      }

      /* subdivise B en b[0..3] (seulement b[0..1] si diss=1):
         b[0]=B, b[1]=&T[tn], b[2]=&T[tn+1], b[3]=&T[tn+2]
         Le coin B->C[0] a pour coordonnées (x,y)

                   +─────c[1]──────+  y+by
                   │  b[3] │  b[2] │
            B =  c[2]────c[4]────c[0] ry
                   │  b[0] │  b[1] │
                   +─────c[3]──────+  y
                   x      rx     x+bx

         Les bords d'un bloc sont numérotés i∈{0,1,2,3} comme ceci:

              1        0: bord rencontré selon X croissant
            ┼───┼      1: bord rencontré selon Y croissant
           2│ B │0     2: bord rencontré selon X décroissant
            ┼───┼      3: bord rencontré selon Y décroissant
              3        NB: le bord opposé de i est (i XOR 2)=(i^2)
      */

      // on ajoute les 2 ou 4 blocs à T en écrasant B
      wpsl_bloc *b[]={ B, T+tn, T+tn+1, T+tn+2 };
      wpsl_bloc const BB=*B; // = copie en dure de *B
      if(diss){ // il y a des blocs égaux dans ce cas
        // coupe X (verticale):   b[0] = (b[0]|b[3]) et b[1] = (b[1]|b[2])
        // coupe Y (horizontale): b[0] = (b[0]|b[1]) et b[1] = (b[3]|b[2])
        b[2]=b[1]; b[3]=b[!k]; if(!k) b[1]=b[0];
      }
      *b[1]=*b[2]=*b[3]=BB; // fait des copies de B, NB: on a déjà b[0]=B
      tn += 3-2*diss; // 1 ou 3 blocs de plus dans T

      // on crée 5 coins c[0..4], qui seront ou pas nouveaux, certains
      // de leurs blocs (2 sur 4) ne sont pas encore connus
      wpsl_coin c[]={
        { .d[0]=C->d[0]+bx, .d[1]=ry, .B[0]=b[1], .B[1]=NULL, .B[2]=NULL, .B[3]=b[2] },
        { .d[0]=rx, .d[1]=C->d[1]+by, .B[0]=b[3], .B[1]=b[2], .B[2]=NULL, .B[3]=NULL },
        { .d[0]=C->d[0],    .d[1]=ry, .B[0]=NULL, .B[1]=b[0], .B[2]=b[3], .B[3]=NULL },
        { .d[0]=rx,    .d[1]=C->d[1], .B[0]=NULL, .B[1]=NULL, .B[2]=b[1], .B[3]=b[0] },
        { .d[0]=rx,         .d[1]=ry, .B[0]=b[0], .B[1]=b[1], .B[2]=b[2], .B[3]=b[3] }
      };

      // On initialise les blocs des 4 coins de B à b[0..3] ce qui ne
      // va pas être fait lors du parcours des 4 bords de B.
      for(i=0;i<4;i++) BB.C[i]->B[(i+2)&3]=b[i];

      if(!diss){
        // On ajoute le coin c[4] à Z car il est nouveau, et aussi aux
        // 4 blocs b[0..3]. Les 4 coins diagonalement opposés à c[4]
        // pour les blocs b[0..3] correspondent aux 4 coins de B. Ils
        // sont donc déjà corrects car les b[0..3] sont initialisés à
        // B. Il manque deux coins pour les blocs b[0..3] qui seront
        // déterminés lorsqu'on saura si c[i] est un coin nouveau ou
        // s'il est déjà dans Z.
        for(i=0;i<4;i++) b[i]->C[(i+2)&3]=Z+zn; // NB: Z+zn correspond à c[4]
        Z[zn++]=c[4]; // un coin de plus dans Z
      }

      // Parcourt chacun des 4 bords (i=0..3) de B selon les
      // coordonnées croissantes pour déterminer si c[i] existe ou pas
      // dans Z. Pour chaque coin rencontré on met à jour ses 2 blocs
      // incidents coté B avec un certain bloc b[i']. Lorsqu'on
      // atteint c[i], on met à jour aussi les 2 blocs externes à B si
      // c[i] est nouveau. Après c[i], on continue la mise à jour mais
      // avec un autre bloc b[i"]. On n'a pas à mettre à jour les
      // coins min et max de B qui ont déjà été correctement
      // initialisés.

      int c1,c2,c3,b1,b2,i0,i1,i2,i3;
      // C[c1] = coin inférieur de B sur bord i
      // C[c2] = coin supérieur de B sur bord i
      // C[c3] = prochain coin sur bloc B[i2] sur bord i        j
      // B[i0] = bloc coté B sur bord i avant C                 ^          B
      // B[i1] = bloc adjacent à B sur bord i avant C        i3 │ i2    i0 │ i3
      // B[i2] = bloc adjacent à B sur bord i après C       B ──C──      ──C──> j
      // B[i3] = bloc coté B sur bord i après C              i0 │ i1    i1 │ i2
      // b[b1] = bloc remplaçant B pour C si avant c[i]
      // b[b2] = bloc remplaçant B pour C si après c[i]
      // propriété: c3=(c1+2)&3, i1=b1=c1, i2=b2=c2, i3=c3 et i0=(i2+2)&3

      for(i=j=0;i<4;i++){ // pour chaque bord i=0..3
        j=1-j; // j=1,0,1,0: dimension du bord i: X (=0) ou Y (=1)
        c1=(i+1)&3, c2=(i+2)&3; if(i%3) SWAP(c1,c2);
        c3=(c1+2)&3, i1=b1=c1, i2=b2=c2, i3=c3, i0=(i2+2)&3;

        // avant c[i]
        C=BB.C[c1];  // C = coin courant = coin inférieur de B du bord i
        r=c[i].d[j]; // r = coordonnées de c[i]
        while(C->B[i2] && C->B[i2]->C[c3]->d[j]<=r){ // hypothèse: le coin C est à jour
          C=C->B[i2]->C[c3]; // prochain coin
          C->B[i0]=C->B[i3]=b[b1]; // met à jour les blocs i0 et i3 de C
        }

        // c[i] est un coin existant ou pas ? c[i] est nouveau si le
        // prochain coin de C n'existe pas ou bien C<>c[i]. Dans les
        // autres cas c'est que C=c[i], et donc a été traité. Si
        // diss=1, et si le bord est parallèle à la coupe (k=j), alors
        // c[i] est le coin inférieur de B. Il ne faut pas traiter la
        // partie avant c[i] qui n'existe pas.
        if(diss && k==j) goto wpsl_bpc; // bord parallèle à la coupe

        if((C->B[i2]==NULL)||(C->d[j]!=r)){ // nouveau coin
          c[i].B[i0]=b[b1], c[i].B[i3]=b[b2]; // met à jour les 2 blocs de c[i] interne à B
          c[i].B[i1]=c[i].B[i2]=C->B[i2]; // met à jour les 2 blocs inconnus de c[i] hors de B
          C=Z+zn; // C pointe sur le nouveau coin
          Z[zn++]=c[i]; // insère c[i] dans Z
        }

        // ici C = coin c[i] de B (nouveau ou pas)
        C->B[i3]=b[b2]; // corrige le bloc i3 de C (=c[i])
        b[b1]->C[b2]=b[b2]->C[b1]=C; // les 2 coins manquants pour les blocs b[b1] et b[b2]

      wpsl_bpc:
        // après c[i] (hypothèse: le coin courant C est à jour)
        r=BB.C[c2]->d[j]; // r = coordonnées du coin max de B
        while(C->B[i2] && C->B[i2]->C[c3]->d[j]<r){ // ne pas traiter le coin max
          C=C->B[i2]->C[c3]; // prochain coin
          C->B[i0]=C->B[i3]=b[b2]; // met à jour les blocs i0 et i3 de C
        }

      }// fin du for(i=...)

      // changements de l'arbre T

      if(diss){
        // NB: Le bloc b[0] est rangé à l'adresse B dans T. Mais
        // attention! l'autre bloc rangé en T+tn, n'est pas b[1] mais
        // b[2]. Car si k=0, on a fait b[1]=b[0].
        if(RANDbit){
          // Pour équilibrer l'arbre T, on met aléatoirement b[2] à
          // droite ou à gauche de b[0].
          b[0]->left=b[2];
          b[2]->right=NULL;
          if(!unif) b[0]->sum=b[2]->sum+SURFACE(b[2]); // met à jour la somme si besoin
        }else{
          b[0]->right=b[2];
          b[2]->left=NULL;
          if(!unif) b[2]->sum=b[0]->sum+SURFACE(b[0]); // met à jour la somme si besoin
        }
      }else{
        // Pour équilibrer un peu plus l'arbre T, on pourrait
        // réordonner les fils. Mais attention! il ne faut pas
        // permuter les blocs dans T, mais simplement les fils de ces
        // blocs. On ne peut pas changer b[0] car on ne connaît son
        // père Il faudrait le stocker lors de la recherche binaire.
        b[0]->left=b[1];
        b[0]->right=b[2];
        b[1]->right=NULL;
        b[2]->left=b[3];
        b[3]->left=b[3]->right=NULL;
        if(!unif){ // met à jour les sommes si besoin
          // NB: assert(b[1]->sum==BB.sum);
          b[0]->sum=b[1]->sum+SURFACE(b[1]);
          b[3]->sum=b[0]->sum+SURFACE(b[0]);
          b[2]->sum=b[3]->sum+SURFACE(b[3]);
        }
      }

    } // fin du répéter n fois ...

    DEBUG(printf("Fin:\n");wpsl_DEBUG;PAUSE;);

    ////////////////////////////////////////////////
    // ici les tableaux T et Z ont été construits //
    ////////////////////////////////////////////////

    /* calcul de Q->rep[..] */

    if(dual){

      /*
         Dans ce cas on calcule une 4-orientation comme ceci. Les
         adjacences d'un bloc B donné sont déterminées par les
         intersections de ses quatres bords représentant un intervalle
         et numérotés i∈{0,1,2,3} comme précédemment.

         Pour que le bloc B soit adjacent au bloc B' par le bord i de
         B et par le bord i' de B', il faut que i et i' s'intersectent
         selon un intervalle non nul. Il n'y aura que deux bords à
         considérer, car si B est adjacent à B' c'est que i'=i^2. À un
         renomage près, on pourra supposer que B est le bloc avec
         i<i', ce qui ne fait que deux cas: i=0 ou i=1.

         Supposons que B est adjacent à B' (intervalle non nul) par
         les bords i et i'. On pose i=[i1,i2] et i'=[i1',i2'] les
         intervalles respectifs. On oriente B->B' dans 3 des 5 cas
         possibles (cf. figure ci-dessous), et bien sûr B<-B'
         sinon. Cas 1 ou 2: i est inclu dans i', soit i1'<=i1<i2<=i2'.
         Cas 3: i chevauche inférieurement i', la plus grande
         extrémité de i est au-dessous de la plus grande extrémité de
         i', soit i1<i1'<i2<i2'. Dans les autres cas, c'est B'->B.

         Adjacence pour le coté 0 du bloc B:

         1: B -> B'   2: B -> B'   3: B -> B'   4: B <- B'   5: B <- B'
         +───++──+    +───++──+         +──+    +───+        +───++──+
         │ B ││B'│    │ B ││B'│    +───+│B'│    │ B │+──+    │ B ││B'│
         +───+│  │    +───++──+    │ B │+──+    +───+│B'│    │   │+──+
              +──+                 +───+             +──+    +───+

         On remarque qu'il ne peut y avoir pour le bloc B qu'un seul
         arc sortant par son bord i. En effet, soit B'_1...B'_k tous
         les blocs adjacents à B par le bord i. Alors un seul des cas
         1,2,3 ne peut s'appliquer et qu'à un seul bloc B'_j car dans
         chaque cas l'extrémité la plus grande de i est incluse dans
         le bord i^2 de B'_j. Et cela ne peut se produire qu'une seule
         fois.

         Au total, le bloc B ne peut avoir que 4 arcs sortants, un par
         bord. Cela peut arriver avec une situation comme celle-ci:

                               +───+───+
                               │   │   │
                               │   +───+───+
                               │   │ B │   │
                               +───+───+───+
                                   │       │
                                   +───────+
       */

      SET_n(tn); // = nombre de sommets dans ce cas
      ALLOCZ(Q->xpos,Q->n,(double)(T[_i].C[0]->d[0]+T[_i].C[2]->d[0]));
      ALLOCZ(Q->ypos,Q->n,(double)(T[_i].C[0]->d[1]+T[_i].C[2]->d[1]));
      Q->k=4; // pour adjacency_rep()
      ALLOC2Z(Q->rep,Q->n,4,-1); // représentation implicite
      wpsl_bloc *Bu,*Bv; // Bu=B et Bv=B'
      int i1,i2,i3,i4;

#define ADJ ((i1<=i3 && i3<i2)||(i3<=i1 && i1<i4)) /* i3∈[i1,i2[ ou i1∈[i3,i4[ */
#define CAS12 (i3<=i1 && i2<=i4)        /* [i1,i2] inclu dans [i3,i4] */
#define CAS3  (i1<i3 && i3<i2 && i2<i4) /* [i1,i2] chevauche inférieurement [i3,i4] */

      for(u=0,Bu=T;u<tn;u++,Bu++){ // pour chaque sommet u, i.e. chaque bloc Bu=T[u] de T
        for(i=j=0;i<2;i++){ // d'abord pour le bord i=0, puis le bord i=1
          j=1-j; // dimension 1 puis 0
          Bv=Bu->C[1+2*i]->B[2]; // Bv = 1er bloc adjacent à Bu
          while(Bv){ // on parcourt les blocs Bv touchant Bu par le bord i de Bu
            i1=Bu->C[1+2*i]->d[j], i2=Bu->C[2]->d[j]; // [i1,i2] = bord i de Bu
            i3=Bv->C[0]->d[j], i4=Bv->C[1+2*j]->d[j]; // [i3,i4] = bord i de Bv
            if(!ADJ) break; // si Bv n'est plus adjacent à Bu
            if(CAS12||CAS3) Q->rep[u][i]=(int)(Bv-T); // Bu->Bv par le bord i de Bu
            else Q->rep[(int)(Bv-T)][i^2]=u; // Bv->Bu par le bord opposé de Bv
            Bv=Bv->C[1+2*j]->B[2]; // Bv = prochain bloc de Bv
          }
        }
      }

#undef ADJ
#undef CAS12
#undef CAS3

    }else{

      /*
         Chaque sommet (=coin) a au plus 4 voisins, deux alignés selon
         X et deux alignés selon Y. Par symétrie, on ne calcule que
         deux voisins pour chaque sommet: le voisin selon les X
         croissant (celui entre les blocs B1 et B2) et les Y croissant
         (celui entre les blocs B2 et B3). Cela donne une
         2-orientation que l'on stocke dans Q->rep[0..1].
      */

      SET_n(zn); // = nombre de sommets dans ce cas
      ALLOCZ(Q->xpos,Q->n,(double)Z[_i].d[0]);
      ALLOCZ(Q->ypos,Q->n,(double)Z[_i].d[1]);
      Q->k=2; // pour adjacency_rep()
      ALLOC2Z(Q->rep,Q->n,2,-1); // représentation implicite

      for(u=0,C=Z;u<zn;u++,C++){ // pour tous sommets u = les coins C = Z[u] de Z
        /*
          Pour déterminer le voisin du sommet u selon les Y croissant
          par exemple (=bord 0), il faut considérer les deux voisins
          possibles: le coin C[3] du bloc B[2] de u et le coin C[2] du
          bloc B[3] de u (cf. figure ci-dessous). Il faut que ces
          coins aient la même abscisse que u et ensuite la plus petite
          ordonnées possible si les deux sont possibles (cas 1).
          Attention! Le voisin peut ne pas exister si les deux coins
          n'ont pas la même abscisse que u (cas 2) ou si le bloc
          n'existe tout simplement pas car u est sur un bord de la
          grille.

              Cas 1        │C[3]──        Cas 2
                     ──C[2]││                C[3]──────────C[2]
                     B[3] │││ B[2              │ B[3] = B[2] │
                     ─────+│+─────             +─────────────+
                    ───────u───────           ────────u────────
                           │                          │

          Pour le voisin de u selon les X croissant c'est pareil mais
          avec les blocs B[1] et B[2], et en inversant les X avec les
          Y.
        */

        for(i=0;i<2;i++){ // pour i=0 (X croissant), puis i=1 (Y croissant)
          wpsl_coin *p1=C->B[i+1]? C->B[i+1]->C[i+2] : NULL;
          wpsl_coin *p2=C->B[i+2]? C->B[i+2]->C[i+1] : p1; // NB: si p2=NULL, alors p1 aussi
          if(p1 && (p1->d[1-i]!=C->d[1-i])) p1=p2;
          if(p2 && (p2->d[1-i]==C->d[1-i])){
            if(p1 && (p1->d[i]<p2->d[i])) p2=p1;
            Q->rep[u][i]=(int)(p2-Z);
          }
        }
      } // fin du for(u=...)
    } // fin du cas classique

    free(T);
    free(Z);
    SETT.XYtype=XY_USER; // coordonnées fixées par l'utilisateur
    return InitXY(Q); // pour les options -xy noise/scale ...

  }

  return 1;
}
#undef DELTA
#undef SURFACE


int ngon(query* const Q)
/*
  Utilise i<j.

  codage de x:
  - bit-0 (x&1): AC connecté à A
  - bit-1 (x&2): BC connecté à B
  - bit-2 (x&4): carré
  - bit-3 (x&8): asymétrie
*/
{
  int const p=Q->param[0];
  int c=Q->param[1];
  int const x=Q->param[2];

  switch(Q->code){

  case QUERY_END:
    return free_pos(Q);

  case QUERY_INIT:
    if(x==-1){
      if(p<3) RET_n(0);
      SET_n(p); // n=p
    }
    if(x==-2){
      if(p<1) RET_n(0);
      SET_n(3*p); // n=3p
    }
    if(x>=0){
      // il faut c dans [0,p/2] et p>=1
      if((c<0)||(c>p/2)||(p<1)) RET_n(0);
      if((x<0)||(x>15)) RET_n(0);
      if(x&4) SET_n(4*p); // n=4p
      else SET_n(3*p); // n=3p
    }

    // donne des coordonnées aux points
    ALLOC(Q->xpos,Q->n);
    ALLOC(Q->ypos,Q->n);
    double const t=M_2PI/Q->n;
    double a=0;
    for(int i=0;i<Q->n;i++){
      Q->xpos[i]=cos(a);
      Q->ypos[i]=sin(a);
      a += t;
    }
    return 0;

  case QUERY_ADJ:;
    int const n=Q->n;
    int u=Q->i;
    int v=Q->j;

    // teste le cycle
    if((v==u+1)||((v==n-1)&&(u==0))) RET_a(1);

    // triangulation à trois fans
    if(x==-1){
      if((v==c)||(u==n-c)) RET_a(1);
      if((u==0)&&(v==n-c)) RET_a(1);
      if((u==0)&&(c<v)&&(v<n-c)) RET_a(1);
      RET_a(0); // u,v non adjacents
    }

    int const p2=2*p; // p2=2p
    int const p3=3*p; // p3=3p
    int s=0; // vrai si asymétrique

    // diagonale du carré central
    if((u==0)&&(x&4)&&(v==p2)) RET_a(1);

    // on se ramène à u<v dans l'intervalle [0,p]
    for(;;){
      if((u<p)&&(v<=p)) break;                               // intervalle [0,p]
      if((p<=u)&&(u<p2)&&(v<=p2)){ u-=p; v-=p; s=1; break; } // intervalle [p,2p]
      if((p2<=u)&&(u<p3)&&(v<=p3)){ u-=p2; v-=p2; break; }   // intervalle [2p,3p]
      if(p3<=u){ u-=p3; v-=p3; s=1; break; }                 // intervalle [3p,n]
      if(u==0){ // cas particulier avec u=0
        if((x&4)&&(x>=0)){
          if(v>=p3){ u=v-p3; v=p; s=1; break; }              // intervalle [3p,n]
        }else if(v>=p2){ u=v-p2; v=p; break; }               // intervalle [2p,n]
      }
      RET_a(0); // u,v non adjacents
    }
    // ici u<v dans [0,p]

    // triangulation récursive
    if(x==-2){
      int k=1;
      if(v==p){ // si v=p -> v = puissance de 2 >=v
        while(v>k) k<<=1;
        v=k;
      }
      k=1;
      int const w=v-u;
      while(w>k) k<<=1;
      if((w==k)&&(v%k==0)) RET_a(1);
      RET_a(0); // u,v non adjacents
    }

    if((u==0)&&(v==p)) RET_a(1); // grand triangle ou carré
    if((x&8)&&s) c=p-c; // asymétrie

    int const A=x&1; // vrai si étoile depuis A
    int const B=x&2; // vrai si étoile depuis B

    if(v<=c){ // si u,v dans [A,C]
      if(A) RET_a(u==0); // étoile depuis A
      RET_a(v==c);       // étoile depuis C
    }
    if(u>=c){ // si u,v dans [C,B]
      if(B) RET_a(v==p); // étoile depuis B
      RET_a(u==c);       // étoile depuis C
    }
    RET_a(0);
  }

  return 1; // fin anormale
}


int ngon2(query* const Q)
/*
  Utilise i<j.

  paramètres:
  Q->param[0] = s = nombre de segments
  Q->sparam = mot binaire de longueur 2(s-1), ex: "1100"
  Q->param[i] = nombre d'arêtes du segment entre les points C_{i-1} et C_i, i=1..s
    si >=0, étoile dans le segment i depuis C_{i-1}
    sinon, étoile dans le segment i depuis C_i

  Une demi-lune [A,B] découpée en s segments [C_{i-1},C_i] avec A=C_0
  et B=C_s.
*/
{
  int const s=Q->param[0];
  int i,p;

  switch(Q->code){

  case QUERY_END:
    return free_pos(Q);

  case QUERY_INIT:
    p=0;
    for(i=1;i<=s;i++) p += Q->param[i];
    SET_n(3*p);

    // donne des coordonnées aux points
    ALLOC(Q->xpos,Q->n);
    ALLOC(Q->ypos,Q->n);
    double const t=M_2PI/Q->n;
    double a=0;
    for(i=0;i<Q->n;i++){
      Q->xpos[i]=cos(a);
      Q->ypos[i]=sin(a);
      a += t;
    }
    return 0;

  case QUERY_ADJ:;
    int const n=Q->n;
    p=n/3;
    int u=Q->i;
    int v=Q->j;

    // teste le cycle
    if((v==u+1)||((v==n-1)&&(u==0))) RET_a(1);

    int const p2=2*p; // p2=2p

    // on se ramène à u<v dans l'intervalle [0,p]
    for(;;){
      if((u<p)&&(v<=p)) break;                               // intervalle [0,p]
      if((p<=u)&&(u<p2)&&(v<=p2)){ u-=p; v-=p; break; }      // intervalle [p,2p]
      if((p2<=u)&&(u<n)&&(v<=n)){ u-=p2; v-=p2; break; }     // intervalle [2p,3n]
      RET_a(0); // u,v non adjacents
    }

    // ici u<v dans [0,p]

    RET_a(0);
  }

  return 1; // fin anormale
}


int behrend(query* const Q)
/*
  Utilise i<j.
  Adjacence en O(log(p)).
*/
{
  int const p=Q->param[0];
  int const k=Q->param[1];
  int a,b,w,s,i;

  switch(Q->code){

  case QUERY_END:
    free(Q->wrap),Q->wrap=NULL;
    return 0;

  case QUERY_INIT:
    if((p<2)||(k<2)) RET_n(0);
    SET_n(p*k);
    /*
      On construit un ensemble X d'éléments de [0,p[ à partir de
      toutes les permutations P de [0,a[ interprétés comme entier en
      base b. Donc |X|=a! et |X|<p. Les entiers a et b doivent
      vérifier:

      1) a<b/k
      2) max{X}<p/(k-1) où max{X}=sum_{i=0}^{a-1} i*b^i
      3) a est maximum

      Principe pour trouver a et b: on part de a=2, et on essaye de
      voir s'il existe un b. Pour cela on choisit b=a*k+1, la plus
      petite valeur possible vérifiant 1), on calcule la somme
      (max{X}) et on vérifie qu'elle ne dépasse pas p/(k-1). Si la
      somme est correcte, on passe à a+1, sinon on a trouvé a et b.
     */

    int const s0=iceil(p,k-1); // NB: s<p/(k-1) => s<Ceil(p/(k-1))

    /* cherche a et b */
    i=a=1,s=0,b=k+1; // NB: b=a*k+1, w=b^i, s=sum i*b^i=max{X}
    while(s<s0)
      if(i==a) a++, b+=k, w=1, i=s=0;
      else s+=i*w, w*=b, i++;

    a--, b-=k; // ici a et b vérifient 1),2),3)

    /* crée l'ensemble X */
    NALLOCZ(int,P,a,_i); // P = permutation sur [0,a[
    ALLOC(Q->wrap,p); // Q->wrap = ensemble X de taille <= p

    s=1; // s=indice courant de Q->wrap, i=0 est réservé pour (a!)
    do{
      Q->wrap[s]=0, w=1;
      for(i=0;i<a;i++) Q->wrap[s]+=P[i]*w, w*=b;
      s++;
    }
    while(NextPermutation(P,a,NULL));
    free(P);
    REALLOC(Q->wrap,s); /* ici s=a!+1, s<=p */
    Q->wrap[0]=--s; // wrap[0]=s=|X|, wrap[1..s]=X

    /* trie X pour test d'adjacence plus rapide, en log(s) */
    QSORT(Q->wrap+1,s,fcmp_int); // ordre croissant
    return 0;

  case QUERY_ADJ:;
    int si=Q->i/p; // stable de i
    int sj=Q->j/p; // stable de j
    if(si==sj) RET_a(0); // pas adjacent
    a=Q->i%p; // rang de i dans son stable
    b=Q->j%p; // rang de j dans son stable
    if((si==0)&&(sj==k-1)){ SWAP(a,b); sj=1; } // NB: sj-si=1
    if(sj-si>1) RET_a(0); // pas adjacent
    // ici i-j ssi b=a+s mod p
    s=(b-a+p)%p;
    RET_a(bsearch(&s,Q->wrap+1,Q->wrap[0],sizeof(int),fcmp_int)!=NULL);
  }
  return 1;
}

int thetagone(query* const Q)
/*
  L'adjacence est en O(k*N).
  Modifie Q->i et Q->j.
  Utilise gabriel().
*/
{
  int const p=Q->param[1];
  int const k=Q->param[2];

  switch(Q->code){

  case QUERY_END:
    return free_pos(Q);

  case QUERY_INIT:
    if(p<3) Q->param[1]=-1; /* p infini */
    if(k<1) RET_n(0);
    return gabriel(Q);

  case QUERY_ADJ:;
    /*
      Adjacence: pour tous les axes t, on cacule P_t(i,j)=distgone(),
      puis on détermine s'il existe un autre sommet z avec P_t(i,z)
      plus petit. Si c'est non (et que P_t(i,j) est finie), alors i
      est adjacent à j, sinon ils ne le sont pas (mais j peut être
      adjacent à i !).
    */
    int t,j;
    double d;

    int const n=Q->param[0];
    double const w=Q->dparam[0];

    for(t=0;t<k;t++){ /* pour tous les axes t */
      d=distgone(Q,t,p,k,w); /* calcule P_t(i,j) */
      if(d<DBL_MAX){ /* si la distance d est finie */
        j=Q->j; // sauvegarde Q->j
        for(Q->j=0;Q->j<n;Q->j++) /* pour tous les autres sommets z (=Q->j), même supprimés ! */
          if((Q->j!=Q->i)&&(distgone(Q,t,p,k,w)<d)) Q->j=n; /* z plus proche ? */
        /* si oui, on arrête: P_t(i,j) contient z */
        if(Q->j==n) RET_a(1); /* on a pas trouvé de sommet z plus proche que j */
        Q->j=j; // restaure Q->j
      }
    }

    /*
      A priori ici il n'y a pas d'arête entre i et j. Il faut
      cependant tester aussi entre j et i car la distance P_t(i,j)
      n'est pas symétrique.
    */
    if(Q->i>Q->j) RET_a(0); /* pas d'arêtes i-j ni j-i */
    SWAP(Q->i,Q->j);
    return thetagone(Q);
  }

  return 1;
}


int squashed(query* const Q)
/*
  Q->rep[i][0..k[: mot du sommet i sur {0,1,2} où la lettre '2'
  remplace le symbole '*'.

  Valeur expérimentale de connectivité pour p=1/3:

   n | 50 | 100 | 200 | 300 | 1000 | 10000 |
  ---o----o-----o-----o-----o------o-------o
   k |  4 |  15 |  18 |  19 |   22 |    28 |

  La probabilité que la distance de Hamming entre deux lettres soit
  non-nulle est q=2((1-q)/2)^2. C'est la probabilité d'avoir 0-1 ou
  1-0. Donc, la probabilité d'arête P_e que deux mots donnés soient
  voisins est

            P_e = 2kq (1-q)^{k-1} = 2q/(1-q) k*(1-q)^k

  C'est en effet deux fois celle de l'arc u->v, c'est-à-dire k*q (la
  distance est 1 à l'une des k positions) et (1-q) pour les k-1
  autres. Par analogie avec les graphes d'Erdos-Reny, lorsque P_e >
  ln(n)/n, alors le graphe est connexe. On a:

  P_e > ln(n)/n  <=>  k*(1-q)^k > ((1-q)/(2q))*ln(n)/n
                 <=>  k*ln(1-q)*e^(k*ln(1-q)) < ln(1-q)*((1-q)/(2q))*ln(n)/n
                 <=>  k*ln(1-q) < W( ln(1-q)*((1-q)/(2q))*ln(n)/n )
                 <=>  k < W(...)/ln(1-q)

  où W(x) est la fonction W de Lambert. Elle vérifie:

            W(x)=y  <=> x=y*e^y

  Elle est croissante pour x>=-1/e. W(-1/e)=-1, W(0)=0, W(e)=1. Si
  x>=e, alors A(x) + (1/2)*B(x) <= W(x) <= A(x) + (e/(e-1))*B(x) où
  A(x)=ln(x)-ln(ln(x)) et B(x)=ln(ln(x))/ln(x). En fait, pour x>=e,

            W(x) ~ ln(x) - ln(ln(x)) + ln(ln(x))/ln(x).

  Si 0<x<1, alors W(1)*x < W(x) < x avec
  W(1) = 0.5671432904097838729999686622... la constante Omega.
*/
{
  int k=Q->param[1];
  int u,t;

  switch(Q->code){

  case QUERY_END:
    return free_rep(Q);

  case QUERY_NAME:
    if(k>NAMEMAX) Erreur(17);
    VIDE(Q->name);
    t=0;
    while(k--)
      if(Q->rep[Q->i][k]==2) t += sprintf(Q->name+t,"%c",'*');
      else t += sprintf(Q->name+t,"%i",Q->rep[Q->i][k]);
    return 0;

  case QUERY_INIT:
    SET_n(Q->param[0]);
    double p=Q->dparam[0]; /* proba d'avoir '*' */
    if(k<0){ // valeur par défaut pour k
      if((p==0)||(p==1)) RET_n(0); // il faut 0<p<1
      double q=(1-p)/2; q=2*q*q; // on veut: q = 2*((1-p)/2)^2;
      double x=log(1-q)*((1-q)/(2*q))*log(Q->n)/Q->n;
      // on veut: k > W(x)/ln(1-q)
      //printf("x=%lf\n",x);
      x=max(-1/M_E,x); // on force x>=-1/e
      // calcule une borne sup sur W(x)
      // si x<e, W(x)>W(1)*x, sinon W(x) >= ln(x) - ln(ln(x)) + 0.5*ln(ln(x))/ln(x)
      if(x<M_E) x*=0.5671;
      else{
        x=log(x)-log(log(x))+0.5*log(log(x))/log(x);
        x /= log(1-q); // x=W(x)/ln(1-q)
      }
      Q->param[1]=k=floor(1+x); // pour avoir k > x
      //printf("k=%i p=%lf q=%lf\n",k,p,q);
    }
    if((k<1)||(k>=Q->n)||(Q->n<2)) RET_n(0);
    ALLOC2(Q->rep,Q->n,k);
    for(u=0;u<Q->n;u++) /* pour tous les sommets u du graphe */
      for(t=0;t<k;t++) /* pour toutes les lettres */
        if(RAND01<p) Q->rep[u][t]=2; /* lettre '*' avec proba p */
        else Q->rep[u][t]=(RAND01<0.5); /* sinon lettre 0 ou 1 */
    return 0;

  case QUERY_ADJ:
    /* est-ce que la distance de Hamming entre rep[i] et rep[j] vaut 1 ? */
    Q->a=0;
    while(k--)
      if(Q->rep[Q->i][k]==1-Q->rep[Q->j][k]){
        Q->a++;
        if(Q->a>1) RET_a(0); /* pas adjacent */
      }
    return 0; /* ici Q->a=0 ou 1 */
  }

  return 1;
}


int udg(query* const Q)
/*
  NB: deux points peuvent avoir les même coordonnées et la norme n'est
  pas forcément symétrique en i,j.
*/
{
  switch(Q->code){

  case QUERY_END:
  case QUERY_INIT:
    return gabriel(Q);

  case QUERY_ADJ:
    if(dist_ij(Q)<=Q->dparam[0]) RET_a(1);
    if(Q->i>Q->j) RET_a(0);
    SWAP(Q->i,Q->j);
    return udg(Q);
  }

  return 1;
}


int rng(query* const Q)
/*
  Adjacence en O(N).
  Utilise gabriel().
  Modifie Q->i, Q->j.
*/
{
  if(Q->code==QUERY_ADJ){
    int const n=Q->param[0];
    double const r=dist_ij(Q); // !!! pas forcément symétrique en i,j
    int const i=Q->i; // sauvegarde Q->i et Q->j
    int const j=Q->j;
    double d1,d2;

    for(Q->j=0;Q->j<n;Q->j++){ // teste même les sommets supprimés
      Q->i=i; d1=dist_ij(Q); // d1=dist(i,k)
      Q->i=j; d2=dist_ij(Q); // d2=dist(j,k)
      if(max(d1,d2)<r){
        if(i>j) RET_a(0); // norme pas forcément symétrique
        Q->i=j,Q->j=i; // inverse Q->i et Q->j
        return rng(Q);
      }
    }
    RET_a(1);
  }

  return gabriel(Q);
}


int knng(query* const Q)
/*
  Adjacence en O(N).
  Utilise gabriel().
  Modifie Q->i, Q->j.
*/
{
  if(Q->code==QUERY_ADJ){
    int const n=Q->param[0];
    int const k=Q->param[1];
    double const r=dist_ij(Q); // !!! pas forcément symétrique en i,j
    int const j=Q->j; // sauvegarde Q->j pour utiliser dist_ij(Q)
    int c=0; // compteur de points à distance < r de i

    /* On compte combien de points j' sont à distance < r de i. Si j
       est parmi les k plus proches, il ne devrait pas avoir plus de k
       sommets strictement plus proche (en comptant i à distance 0 <
       r). */

    for(Q->j=0;Q->j<n;Q->j++) /* teste même les sommets supprimés */
      if(dist_ij(Q)<r){ if(c==k) Q->j=n; else c++; } /* alors d(k,i)<d(i,j) */

    if(Q->j==n) RET_a(1); // ici j est parmi les k plus proches de i

    /* Avant de dire que i a pour voisin j, il faut tester si j a pour
       voisin i car le test n'est pas symétrique. */

    if(Q->i>j) RET_a(0);
    Q->j=Q->i, Q->i=j; // inverse Q->i et Q->j
    return knng(Q);
  }

  return gabriel(Q);
}


int hexagon(query* const Q)
/*
  Utilise i<j.

  On voit le graphe comme une grille de p+1 lignes de 2q+2 colonnes
  allant du coin en bas à droite (0,0) au coin (p,2q+1) (en notation
  (ligne,colonne)), et dans laquelle deux sommets ont été supprimés: le
  coin (0,2q+1) et le coin (p,2q+1) si p est impair, le coin (p,0) si
  p est pair. Les numéros sont consécutifs sur une ligne, de haut en
  bas.

  Ex:

  hexagon 3 2   hexagon 2 3

  o-o-o-o-o x   o-o-o-o-o-o-o x
  |   |   |     |   |   |   |
  o-o-o-o-o-o   o-o-o-o-o-o-o-o
    |   |   |     |   |   |   |
  o-o-o-o-o-o   x o-o-o-o-o-o-o
  |   |   |
  o-o-o-o-o x

*/
{
  int li,lj,ci,cj;

  int const p=Q->param[0];
  int const q=Q->param[1];
  int const t=(q<<1)+2; /* longueur d'une ligne */

  switch(Q->code){

  case QUERY_INIT:
    RET_n((p+1)*t-2);

  case QUERY_ADJ:;
    // pour éviter de modifier Q
    int i=Q->i;
    int j=Q->j;

    if(i>=t-1) i++; /* on insère virtuellement le coin (0,2q+1) */
    if(j>=t-1) j++;
    if((p&1)==0){ /* si p est impair, on a rien à faire */
      if(i>=p*t) i++; /* on insère virtuellement le coin (p,0) si p est pair */
      if(j>=p*t) j++;
    }

    /* on calcule les coordonnées de i et j placés sur cette
       grille (avec les coins manquant) */

    li=i/t;ci=i%t;
    lj=j/t;cj=j%t;

    /* utilise le fait que i<j: dans le dernier cas lj=li+1 */
    RET_a(
          ((li==lj)&&(abs(ci-cj)==1)) ||
          ((ci==cj)&&(lj==(li+1))&&((ci&1)==(li&1)))
          );
  }

  return 1;
}


int whexagon(query* const Q)
/*
  Utilise i<j et hexagon(Q).
  Modifie Q->i et Q->j.
*/
{
  int li,ci,lj,cj;
  int const p=Q->param[0];
  int const q=Q->param[1];
  switch(Q->code){

  case QUERY_INIT:
    hexagon(Q);
    RET_n(Q->n+p*q);

  case QUERY_ADJ:;
    int t=Q->n-p*q; /* t=nombre de sommets de l'hexagone */

    /* teste si i et j sont dans l'hexagone */
    if((Q->i<t)&&(Q->j<t)) return hexagon(Q);

    /* teste si i et j sont hors l'hexagone */
    if((Q->i>=t)&&(Q->j>=t)) RET_a(0);

    /* on a i dans l'hexagone et j en dehors car i<j */
    lj=(Q->j-t)/q;cj=(Q->j-t)%q; /* j est le centre de l'hexagone (lj,cj) */
    t=(q<<1)+2; /* t=longueur d'une ligne de l'hexagone */

    /* on calcule les coordonnées de i dans l'hexagone */
    if(Q->i>=t-1) Q->i++; /* on corrige */
    if(((p&1)==0)&&(Q->i>=p*t)) Q->i++; /* on recorrige */
    li=Q->i/t;ci=Q->i%t; /* (li,ci) coordonnées de i */

    RET_a( ((li==lj)||(li==(lj+1))) && (abs(2*cj+1+(lj&1)-ci)<2) );
  }

  return 1;
}


int hanoi(query* const Q)
/*
  Modifie Q->i et Q-j.

  Adjacence: on écrit i (et j) en base b, mot de n lettres. i et j
  sont adjacents ssi i=Puv...v et j=Pvu...u où P est un préfixe
  commun, et u,v des lettres qui se suivent (modulo b).
*/
{
  int ri,rj,u,v,k;
  int const n=Q->param[0];
  int const b=Q->param[1];
  switch(Q->code){

  case QUERY_NAME:
    if(b<10) name_base(Q->name,Q->i,b,n,"","",1);
    else name_base(Q->name,Q->i,b,n,",","",1);
    return 0;

  case QUERY_INIT:
    if(b<2) RET_n(0);
    for(Q->n=k=1;k<=n;k++) Q->n *= b; /* #nombre de sommets = b^n */
    return 0;

  case QUERY_ADJ: /* on égraine les chiffres en base b */

    for(ri=rj=k=0;k<n;k++){
      if(ri!=rj) break; /* on s'arrête dès qu'on diffère, on garde k */
      ri=Q->i%b; Q->i/=b; /* ri=dernier chiffre, i=i sans dernier chiffre */
      rj=Q->j%b; Q->j/=b; /* rj=dernier chiffre, j=j sans dernier chiffre */
    }
    if((((ri+1)%b)!=rj)&&(((rj+1)%b)!=ri)) RET_a(0); /* alors pas voisin */

    u=ri; v=rj; /* ici u et v sont consécutifs (mod b) */
    for(;k<n;k++){
      ri=Q->i%b; Q->i/=b;
      rj=Q->j%b; Q->j/=b;
      if(ri!=v) RET_a(0); /* pas bon */
      if(rj!=u) RET_a(0); /* pas bon */
    }
    RET_a(1);
  }

  return 1;
}


int sierpinski(query* const Q)
/*
  On utilise Q->rep[i][k] pour représenter le sommet i. C'est un mot
  d'au plus n lettres de [0,b[. On pose rep[i][n]=L où L est la
  longueur du mot.

  Le mot du sommet i représente la suite des cycles auxquels il
  appartient, sauf s'il est l'un des b sommets initiaux. Prennons
  b=3. Les 3 sommets du triangle sont 0,1,2. Si n>1, les autres
  sommets commenceront tous par 0. On a alors 3 autres triangles,
  numérotés 0,1,2, le triangle i à pour sommet le sommet i. Les 3
  sommets internes sont 00,01,02. Le sommet 00 partage les triangles 0
  et 1, 01 les triangles 1 et 2, 02 les triangles 2 et 0. Si n>2, tous
  les autres sommets commenceront par 00, 01 ou 02 suivant le
  sous-triangle auquel ils appartiennent. Dans le sous-triangle 0, les
  3 sommets internes seront 000, 001, 002. Etc.

  Ex: n=2 b=3         0
                     /  \
                   00 -- 02
                  /  \  /  \
                 1 -- 01 -- 2

  Adjacence:

  CAS 1: extrémité (|i|=1 et |j|=n)
  Si i=x et n>1, alors il est voisin de:
  - 0 x^{n-2} x
  - 0 x^{n-2} (x-1)
  Si i=x et n=1, alors c'est le CAS 2.

  Soit P=le plus préfixe commun entre i et j, et k=|P|

  CAS 2: sommet du triangle le plus interne (|i|=|j|=n)
  Si i=Px, k=n-1, et n>0, alors il est voisin de:
  - P (x+1)
  - P (x-1)

  CAS 3: sommet entre deux triangles (1<|i|<n et |j|=n)
  Si i=Px, alors:

  CAS 3.1: i=P=Qx est préfixe de j (k=|i|).
  Alors il est voisin de:
  - P (x+1)^{n-k-1} x
  - P (x+1)^{n-k-1} (x+1)

  CAS 3.2: i=Px.
  Alors il est voisin de:
  - P (x+1) x^{n-p-2} x
  - P (x+1) x^{n-p-2} (x-1)

*/
{
  int k,t,r,x,c,li,lj;
  int const n=Q->param[0];
  int const b=Q->param[1];
  switch(Q->code){

  case QUERY_END:
    return free_rep(Q);

  case QUERY_NAME:
    if(b<10) name_vector(Q->name,Q->rep[Q->i],Q->rep[Q->i][n],"","",1,"%i");
    else name_vector(Q->name,Q->rep[Q->i],Q->rep[Q->i][n],",","()",1,"%i");
    return 0;

  case QUERY_INIT:
    if((b<3)||(n<1)) RET_n(0); /* graphe vide, graphe non défini */
    for(Q->n=b,k=2;k<=n;k++) Q->n=b*Q->n-b;
    ALLOC2(Q->rep,Q->n,n+1); /* rep[t][k]=k-ème lettre du sommet t */
    for(t=0;t<Q->n;t++){ /* calcule les noms */
      x=t;
      k=r=0;
      if(x<b) Q->rep[t][0]=x; /* un des b sommets du 1er cycle ? */
      else{
        x -= b;
        for(;;){
          Q->rep[t][k++]=r;
          if(x<b) { Q->rep[t][k]=x; break; }
          x -= b; r=x%b; x /= b;
        }
      }
      Q->rep[t][n]=k+1-(n==0); /* longueur du mot, corrige si n=0 */
    }
    return 0;

  case QUERY_ADJ:
    li=Q->rep[Q->i][n]; /* longueur de i */
    lj=Q->rep[Q->j][n]; /* longueur de j */
    /* propriété: si i<j, alors li<=lj */
    if(lj<n) RET_a(0);

    /* CAS 1 */
    if((li==1)&&(n>1)&&(Q->rep[Q->j][0]==0)){
      x=Q->rep[Q->i][0];
      for(c=t=1;t<=n-2;t++) if(Q->rep[Q->j][t]!=x) { c=0; break; }
      if(c){ /* c=vrai ssi j=0x^(n-2) */
        if(Q->rep[Q->j][n-1]==x) RET_a(1);
        if(Q->rep[Q->j][n-1]==((x-1+b)%b)) RET_a(1);
      }
    }

    /* calcule k=longueur du préfixe commun */
    for(k=0;(k<li)&&(k<lj)&&(k<n);k++)
      if(Q->rep[Q->j][k]!=Q->rep[Q->i][k]) break;

    /* CAS 2 */
    if((li==n)&&(k==n-1)){
      x=Q->rep[Q->i][k];
      if(Q->rep[Q->j][k]==((x+1)%b)) RET_a(1);
      if(Q->rep[Q->j][k]==((x-1+b)%b)) RET_a(1);
    }

    /* CAS 3 */
    if((li==1)||(li==n)) RET_a(0);
    x=Q->rep[Q->i][li-1];
    /* ici on a 1<|i|<n, |j|=n, et x=dernière lettre de i */

  /* CAS 3.1 */
  if(k==li){
    for(t=k;t<=n-2;t++) if(Q->rep[Q->j][t]!=((x+1)%b)) break;
    if(t>n-2){
      if(Q->rep[Q->j][n-1]==x) RET_a(1);
      if(Q->rep[Q->j][n-1]==((x+1)%b)) RET_a(1);
    }
  }

  /* CAS 3.2 */
  if((k==li-1)&&(Q->rep[Q->j][k]==((x+1)%b))){
    for(t=k+1;t<=n-2;t++) if(Q->rep[Q->j][t]!=x) break;
    if(t>n-2){
      if(Q->rep[Q->j][n-1]==x) RET_a(1);
      if(Q->rep[Q->j][n-1]==((x-1+b)%b)) RET_a(1);
    }
  }

  RET_a(0); /* si i>j, alors on ne fait rien */
  }

  return 1;
}


int banana(query* const Q)
/*
  Utilise i<j.

  Chaque branche à son centre numéroté 0 et est connecté au sommet n-1
  par sa branche numéro 1. Cela donne pour n=k=3:


                  23 23 23
                  \| \| \|
                   0  0  0
                   |  |  |
                   1  1  1
                    \ | /
                     n-1
*/
{
  int const n=Q->param[0];
  int const k=Q->param[1]+1; // Atention! c'est +1
  switch(Q->code){

  case QUERY_INIT:
    if((n<=0)||(k<1)) RET_n(0);
    RET_n(n*k+1);

  case QUERY_ADJ:
    if(Q->j==Q->n-1) RET_a(Q->i%k==1);
    RET_a((Q->i/k==Q->j/k)&&(Q->i%k==0));
  }
  return 1;
}


int rpartite(query* const Q)
/*
  Utilise i<j.

  Les sommets sont numérotés consécutivement dans chacune des
  parts. Utilise le tableau Q->wrap en interne: wrap[k]=a_1+...+a_k
  est la k-ième somme partielle, avec wrap[0]=0. Donc les sommets de
  la part i sont numérotés de wrap[i-1] à wrap[i] (exclu).
*/
{
  int k,s,r=Q->param[0];
  switch(Q->code){

  case QUERY_END:
    free(Q->wrap);Q->wrap=NULL;
    return 0;

  case QUERY_INIT:
    if(r<=0) RET_n(0);
    free(Q->wrap);ALLOC(Q->wrap,r);
    Q->n=Q->wrap[0]=0;
    for(k=1;k<=r;k++){
      if(Q->param[k]<=0) RET_n(0);
      Q->n += Q->param[k];
      Q->wrap[k]=Q->n;
    }
    return 0;

  case QUERY_ADJ:
    /*
      Pour calculer l'adjacence, avec i<j, on calcule les numéros de
      la part de i et de j: adjacent ssi part(i)<>part(j). Pour cela,
      on fait une recherche dichotomique de la part de i (c'est-à-dire
      d'un k tq wrap[k]<=i<wrap[k+1]). La complexité est O(log(r)),
      r=#parts.
    */

    /* Cherche la part de i dans [s,r[: au départ c'est dans [0,r[ */
    s=0;
    k=r/2;
    while(s<r){
      if(Q->i<Q->wrap[k]){
        if(Q->j>=Q->wrap[k]) RET_a(1); /* i et j sont dans des parts <> */
        r=k; /* ici i<j<wrap[k]: on cherche dans [s,k[ */
        k=(s+k)>>1;
      }else{ /* ici wrap[k]<=i<j */
        if(Q->j<Q->wrap[k+1]) RET_a(0); /* i et j sont dans la part k */
        s=k; /* ici wrap[k]<=i<j: on cherche dans [k,r] */
        k=(k+r)>>1;
      }
    }
    RET_a((Q->j>=Q->wrap[k+1])); /* ici i est dans la part k. On vérifie si j aussi */
  }

  return 1;
}


int aqua(query* const Q)
/*
  On se sert de rep[i][0..n], n=param[0].
*/
{
  int n=Q->param[0]; /* n=nombre de paramètres */
  int *C=Q->param+1; /* C=tableau de contraintes */
  int k,x,y,t;

  switch(Q->code){

  case QUERY_END:
    return free_rep(Q);

  case QUERY_NAME:
    name_vector(Q->name,Q->rep[Q->i],n,",","",1,"%i");
    return 0;

  case QUERY_INIT:
    x=*C; /* s=Q->param[1]=premier terme=la somme */
    if(n<0) n=0;
    int *S=NextPart(NULL,n,x,C);
    Q->n=0; /* calcule une fois Q->n pour ALLOC2() */
    do Q->n++; while(NextPart(S,n,x,C));
    ALLOC2(Q->rep,Q->n,n); /* ici Q->n>0 */
    Q->n=0; /* calcule les sommets */
    do{
      for(k=0;k<n;k++) Q->rep[Q->n][k]=S[k];
      Q->n++;
    }while(NextPart(S,n,x,C));
    free(S);
    return 0;

  case QUERY_ADJ:
    if(Q->i==Q->j) RET_a(0);

    /* compte et mémorise les différences entre rep[i] et rep[j]: il y en a au moins 2 */
    for(k=0,x=y=-1;k<n;k++)
      if(Q->rep[Q->i][k]!=Q->rep[Q->j][k]){
        if((x>=0)&&(y>=0)) RET_a(0); /* si plus de 2 différences, alors pas d'arc */
        if(x<0) x=k; else if(y<0) y=k;
      }

    /* soit on a versé x vers y, soit le contraire */
    /* k=quantité que l'on peut verser de x à y */
    for(t=0;t<2;t++){ // les deux cas sont identiques en inversant x et y
      k=min(C[y],Q->rep[Q->i][x]+Q->rep[Q->i][y]) - Q->rep[Q->i][y];
      if((Q->rep[Q->j][y]==Q->rep[Q->i][y]+k)&&
         (Q->rep[Q->j][x]==Q->rep[Q->i][x]-k)) RET_a(1);
      SWAP(x,y); // inverse x et y
    }
    RET_a(0);
  }

  return 1;
}


int flower_snark(query* const Q)
{
  int i=Q->i,j=Q->j; // pour ne pas modifier Q->i et Q->j
  int const u=(j>>2)-(i>>2); /* i<j, donc u>=0 */
  int const k=Q->param[0];
  switch(Q->code){

  case QUERY_NAME:
    sprintf(Q->name,"%c%i",((i&3)==0)? 'c' : 't'+(i&3),i>>2);
    return 0;

  case QUERY_INIT:
    RET_n(k<<2);

  case QUERY_ADJ:
    i &= 3;
    j &= 3;
    if(u==0) RET_a((i==0));
    if((u==1)&&(i==j)) RET_a((i>0));
    if(u!=k-1) RET_a(0);
    i*=j;
    RET_a(((i==1)||(i==6)));
  }

  return 1;
}


int gear(query* const Q)
/*
  Utilise i<j.
  Utilise cage().
  Attention! modifie Q->param[0].
*/
{
  switch(Q->code){

  case QUERY_INIT:
    Q->param[1]=Q->param[0]<<1; // 2n
    Q->param[0]=3; Q->param[2]=2; Q->param[3]=0;
    RET_n(Q->param[1]+1); // 2n+1 sommets

  case QUERY_ADJ:
    if(Q->j<Q->param[1]) return cage(Q);
    RET_a( (Q->j==Q->param[1])&&((Q->i&1)==0) );
  }

  return 1;
}


int biggs(query* const Q)
/*
  Utilise i<j.

  Les sommets sont partitionnés en six blocs de n sommets de numéro
  consécutifs. Les blocs sont connectés selon le H graphe selon un
  produit cartésien: les sommets homologues dans chaque blocs (de même
  modulo n) sont adjacents. Chaque bloc correspond à un anneau de
  cordes de longueur c=0,1,2,4,8 répartis comme ceci:

                c=2^2     c=2^0
    2   0     [2n,3n[    [0,n[
    |   |        |         |
    5---4       c=0 ----- c=0
    |   |     [5n,6n[   [4n,5n[
    1   3        |         |
                c=2^1     c=2^3
               [n,2n[   [3n,4n[

  Donc deux sommets de deux blocs différents sont adjacents si leur
  bloc sont adjacent dans H et s'ils ont mêmes modulo n (sommets
  homologues). Et deux sommets dans un même bloc sont adjacents si
  leurs différences modulo n vaut c. Sinon, ils ne sont pas adjacents.
*/
{
  int const n=Q->param[0];
  switch(Q->code){

  case QUERY_INIT:
    RET_n(6*n);

  case QUERY_ADJ:;
    int const x=Q->i/n; // numéro d'intervalle pour i
    int const y=Q->j/n; // numéro d'intervalle pour j
    // intervalle différent
    if(x<y){
      if(Q->i%n!=Q->j%n) RET_a(0); // sommets homologues ?
      if(x==4) RET_a(1); // arête 4-5 de H
      if((y==5)&&(x==1||x==2)) RET_a(1); // arêtes 2-5 ou 1-5
      if((y==4)&&(x==0||x==3)) RET_a(1); // arêtes 0-4 ou 3-4
      RET_a(0);
    }
    // même intervalle
    int const c=(x<4)? 1<<x : 0; // c=0,1,2,4,8
    RET_a( (((Q->i+c)%n)==Q->j%n) || (((Q->j+c)%n)==Q->i%n) );
  }

  return 1;
}


int parachute(query* const Q)
/*
  Utilise i<j.
  Utilise fan().
  Paramètre caché: Q->param[1].
*/
{
  switch(Q->code){

  case QUERY_INIT:
    Q->param[1]=2;
    RET_n(Q->param[0]+3);

  case QUERY_ADJ:
    if(Q->j==Q->n-1) RET_a(Q->i==Q->n-2);
    return fan(Q); // ici i<j<n-1
  }

  return 1;
}


int arboricity(query* const Q)
/*
  Marche en orienté.

  Utilise Q->rep[i][0..k[ pour la représentation implicite, les k
  pères du sommet i, où k=Q->param[1]. Si Q->rep[i][j]<0, c'est que le
  père j de i n'existe pas (i est une racine de la forêt j par
  exemple).
*/
{
  switch(Q->code){

  case QUERY_END:
    free_graph(Q->G); Q->G=NULL;
    return free_rep(Q);

  case QUERY_ADJ:
    return adjacency_rep(Q);

  case QUERY_GRAPH:
    return graph_rep(Q);

  case QUERY_INIT: /* calcule Q->n et Q->rep[i][0..k-1] */
    SET_n(Q->param[0]);
    int const k=Q->param[1];
    if(k<1) RET_n(0);       /* il faut k>0 */
    Q->k=k; // pour adjacency_rep()
    ALLOC2(Q->rep,Q->n,k);  // rep=représentation finale
    NALLOCZ(int,P,Q->n,_i); // P=permutation aléatoire
    NALLOC(int,T,Q->n);     // T=arbre aléatoire
    int t,v;

    for(t=0;t<k;){ /* pour chaque arbre */
      Dyck(T,Q->n-1,1,DYCK_TREE); /* calcule un arbre aléatoire T */
      T[0]=0; /* racine = 0 plutôt que -1, car P[-1] n'existe pas ! */
      for(v=0;v<Q->n;v++) Q->rep[P[v]][t]=P[T[v]]; /* copie et permute le père */
      Q->rep[P[0]][t]=-1; /* père de la racine = -1 */
      if(++t<k) Permute(P,Q->n); /* si pas fini, on permute aléatoirement P */
    }

    free(T);
    free(P);
    return 0;

  }

  return 1;
}


int kpage(query* const Q)
/*
  Utilise rep[] pour la représentation implicite. Chaque sommet i
  possède 2k pères: rep[i][2p] et rep[i][2p+1] sont les 2 pères du
  sommet i de la page p (p-ème outerplanar), p=0...k-1. Pour le
  générer, on fait l'union de k outerplanars connexes enracinés et
  plan ("outer-plan" en fait). Chacun est numérotés selon un parcours
  de la face extérieure avec une permutation circulaire aléatoire,
  sauf le premier. Pour l'adjacence on fait comme pour un graphe
  d'arboricité 2k. Le pagenumber d'un ne peut dépasser ceil(n/2), mais
  des valeurs de k plus grandes sont quand même autorisées.

  Le tirage de chaque outerplanar est construit à partir d'un arbre
  bicolorié (couleur 0 ou 1). Le 2e parent de u existe si u est
  colorié (disons à 1). Il vaut alors le prochain sommet non-related
  de u. On ne tient pas compte de la dernière branche, ces sommets
  n'ayant jamais de 2e parent. Ce tirage est uniforme sur les
  "outer-plan" connexes.
*/
{
  switch(Q->code){

  case QUERY_END:
    free_graph(Q->G); Q->G=NULL;
    return free_rep(Q);

  case QUERY_ADJ:
    return adjacency_rep(Q);

  case QUERY_GRAPH:
    return graph_rep(Q);

  case QUERY_INIT:
    SET_n(Q->param[0]);
    int u,p,q,t,z,k,c;
    k=Q->param[1]; /* k=nombre de pages <= ceil{n/2} */
    if(k<1) RET_n(0); /* il faut k>0 */
    Q->k=(k<<1); // pour adjacency_rep()
    ALLOC2(Q->rep,Q->n,Q->k);
    NALLOC(int,T,Q->n); /* T=arbre aléatoire */
    /*
      On veut, pour chaque page p:
      rep[u][2p+0]=père1 de u
      rep[u][2p+1]=père2 de u
    */

    for(p=q=0;p<k;p++,q++){ /* pour chaque page p=0...k-1. Attention! q=2*p */
      Dyck(T,Q->n-1,1,DYCK_TREE); /* calcule un arbre DFS aléatoire T */

      /* c=permutation circulaire aléatoire pour les noms de sommets */
      if(p) c=randomu(Q->n); else c=0; /* aucune permutation pour p=0 */

      /* calcule le père1 des sommets, le père dans T */
      Q->rep[c][q]=-1; /* la racine n'a pas de père */
      for(t=1;t<Q->n;t++) /* parcourt les sommets t de T selon le DFS, sauf la racine */
        Q->rep[(t+c)%Q->n][q]=(T[t]+c)%Q->n;

      /* calcule le père2 des sommets */

      /* Principe: le sommet courant est t. Chaque fois qu'on démarre
         une nouvelle branche (t-T[t]>1), alors on parcourt les
         sommets u allant de t-1 à T[t] non compris (la branche donc)
         et décide pour chaque u de le connecter ou pas vers t (t qui
         est donc le prochain non-related de u). NB: On ne parcourt
         qu'au plus deux fois chacun des sommets. */

      q++; /* pour le père2 */
      Q->rep[c][q]=-1; /* la racine n'a pas de père */
      for(t=1;t<Q->n;t++){ /* parcourt les sommets t de T selon le DFS, sauf la racine */
        u=(t+c)%Q->n; /* u=sommet du graphe correspondant à t */
        Q->rep[u][q]=-1; /* par défaut, pas de père2 */
        if(t-T[t]>1){ /* ici t démarre une nouvelle branche */
          z=t-1; /* z=dernier sommet de la branche précédante */
          while(z!=T[t]){ /* z parcourt la branche précédante */
            if(RANDbit) Q->rep[(z+c)%Q->n][q]=u; /* ajoute un voisin vers u si coloré */
            z=T[z]; /* z descend le long de la branche */
          }
        }
      }
    }

    DEBUG(
          for(p=0;p<k;p++){
            ruling("―",10);printf("\n");
            printf("page %i:\n",p);
            for(u=0;u<Q->n;u++)
              printf("%i: %i %i\n",u,Q->rep[u][2*p],Q->rep[u][2*p+1]);
          }
          ruling("―",10);printf("\n");
          );

    free(T);
    return 0;
  }

  return 1;
}


int cactus(query* const Q)
/*
  Q->rep[i][0..1] sont les 2 pères du sommet i. L'algorithme est le
  même que pour un outerplanar (soit un k-page avec k=1) sauf qu'un
  sommet u démarrant une nouvelle branche ne peut avoir qu'au plus
  seul voisin z dans la branche précédante. Mais cela ne suffit
  pas. Il faut de plus qu'aucun sommet entre z et T[u] n'ait déjà de
  voisin dans sa branche précédante.
*/
{
  switch(Q->code){

  case QUERY_END:
    free_graph(Q->G); Q->G=NULL;
    return free_rep(Q);

  case QUERY_ADJ:
    return adjacency_rep(Q);

  case QUERY_GRAPH:
    return graph_rep(Q);

  case QUERY_INIT:
    SET_n(Q->param[0]);
    int u,z,t;
    Q->k=2; // pour adjacency_rep()
    ALLOC2(Q->rep,Q->n,2);
    NALLOC(int,T,Q->n); /* T=arbre DFS aléatoire */
    Dyck(T,Q->n-1,1,DYCK_TREE); /* calcule un arbre DFS aléatoire T */
    for(u=0;u<Q->n;u++) Q->rep[u][0]=T[u],Q->rep[u][1]=-1; /* père0 = T[u], père1 = -1 au départ */
    for(u=1;u<Q->n;u++){ /* parcourt les sommets u de T selon le DFS, sauf la racine */
      if(u-T[u]>1){ /* ici u démarre une nouvelle branche */
        z=u-1; /* z=dernier sommet de la branche précédante */
        t=0; /* t=sommet de la branche vers lequel u va pointer */
        while(z!=T[u]){
          if((t==0)&&RANDbit) t=z; /* u veut choisir z */
          if((t)&&(Q->rep[z][1]>0)) t=0; /* pas bon, z dessous t à déjà un voisin */
          z=T[z]; /* sommet suivant de la branche */
        }
        if(t) Q->rep[u][1]=t; /* c'est bon, u peut choisir t */
      }
    }
    free(T);
    return 0;
  }

  return 1;
}


int planar(query* const Q)
/*
  Q->rep[u][0..1] = représentation implicite de u, ses au plus deux
  pères.
*/
{
  switch(Q->code){

  case QUERY_END:
    free_graph(Q->G); Q->G=NULL;
    return free_rep(Q);

  case QUERY_ADJ:
    return adjacency_rep(Q);

  case QUERY_GRAPH:
    return graph_rep(Q);

  case QUERY_INIT:;
    int n=Q->param[0]; // n=nombre de faces
    int f=Q->param[1]; // f=taille maximum des faces internes
    int d=Q->param[2]; // d=degré des sommets internes
    int const w=(f<0); // w=vrai ssi face de taille au plus |f|

    f=abs(f);
    if((f<3)||(n<=0)) RET_n(0);

    /* Le nombre maximum de sommets du graphe est a priori
       f+(n-1)*(f-2) = n(f-2)+2: 1 cycle de taille f au départ et on
       crée, pour chaque autre face, au plus f-2 nouveaux sommets */

    int k=n*(f-2)+2;     // k=nombre max de sommets
    if(d<0) d=k;         // pas de contraintes de degré
    NALLOCZ(int,A,k,-1); // A[u]=1er voisin de u, aucun par défaut
    NALLOCZ(int,B,k,-1); // B[u]=2e voisin de u, aucun par défaut
    NALLOC(int,C,k);     // C[i]=u=i-ème sommet u de la face extérieure
    NALLOC(int,T,k);     // pour mettre à jour C
    NALLOCZ(int,D,k,2);  // D[u]=degré du sommet u, 2 par défaut

    /* initialisation de la 1ère face = 1ère face extérieure */
    int fr=(w)? 3+randomu(f-2) : f; // fr=taille de la 1ère face
    for(Q->n=0;Q->n<fr;Q->n++){
      A[Q->n]=(Q->n+1)%fr; // père vers le prochain du cycle
      C[Q->n]=Q->n; // face extérieure
    }
    int c=Q->n; // c=|C|=nombre de sommets de la face extérieure */
    int a,b,t,s,p,u;

    /* ajoute les n-1 autres faces */
    /* ici Q->n est le nouveau sommet courant */

    while((--n)>0){ // tant qu'il reste une face à faire
      fr=(w)? 3+randomu(f-2) : f; // fr=taille de la nouvelle face
      k=randomu(c); // C[k]=un sommet de C au hasard
      A[Q->n]=C[k]; // 1er père de C[k]
      D[C[k]]++; // un voisin de plus pour C[k]

      /* on va tester les voisins valides (degré interne >= d) autour
         de C[k], puis en choisir un au hasard. Enfin on le connectera
         par un chemin jusqu'au nouveau sommet courant, Q->n, et on
         mettra à jour la face extérieure. */

      p=min(fr-2,c/2); // p=nombre maximum de sommets de part et
                        // d'autre de C[k] dont il faut tester le degré

      /* teste les successeurs de C[k] sur C: C[k+1]...C[k+p] */
      for(a=1;a<=p;a++) if(D[C[(k+a)%c]]<d) break;
      if(a>p) a--;
      // ici on peut se connecter à n'importe quel sommet entre C[k+1]..C[k+a]

      /* teste les prédécesseurs de C[k] sur C: C[k-1]...C[k-p] */
      for(b=1;b<=p;b++) if(D[C[(k-b+c)%c]]<d) break;
      if(b>p) b--;
      // ici on peut se connecter à n'importe quel sommet entre C[k-1]..C[k-b]

      t=randomu(a+b); // choisit 1 indice parmi [0,a+b[
      if(t<a) s=1; else{ s=-1; t-=a; }
      p=fr-t-3; // p=nombre de sommets du chemin, Q->n non compris, p=0 possible

      // t random dans [0,a[ si s>0
      // t random dans [0,b[ si s<0
      // s>0 => chemin = C[k]-N-(N+1)- ... - (N+p)-C[k+t+1]
      // s<0 => chemin = C[k-t-1]-(N+p)- ... - (N+1)-N-C[k]

      b=(k+s*(t+1)+c)%c; // C[b]=C[k+t+1] ou C[k-t-1]=sommet à connecter
      D[C[b]]++; // un voisin de plus pour C[b]
      for(u=Q->n;u<Q->n+p;u++) B[u]=u+1; // adjacence du chemin
      B[u]=C[b]; // le dernier sommet du chemin pointe sur C[b], u=Q->n possible

      /* mise à jour de C: on supprime d'abord les sommets de C qui
         vont passer à l'intérieur, puis on calcule dans T la nouvelle
         face extérieur (en sautant les sommets effacés de C):
         - si s>0, il faut supprimer C[k+1]...C[k+t]
         - si s<0, il faut supprimer C[k-t]...C[k-1]
      */
      for(u=1,k+=c;u<=t;u++) C[(k+u*s)%c]=-1; // supprime des sommets de C

      /* créer la nouvelle face extérieure T, a=|T| */
      for(u=a=0;u<=p;u++) T[a++]=Q->n++; // commence par les p+1 nouveaux sommets
      for(u=0,b+=c;u<c;u++) // le reste de l'ancienne face extérieure
        if(C[(b+u*s)%c]>=0) T[a++]=C[(b+u*s)%c];

      SWAP(C,T); // échange C et T
      c=a; // nouvelle taille de C
    }

    free(T);
    free(C);
    free(D);

    /* recopie A,B dans Q->rep */
    Q->k=2; // pour adjacency_rep()
    ALLOC2(Q->rep,Q->n,2);
    for(u=0;u<Q->n;u++){
      Q->rep[u][0]=A[u];
      Q->rep[u][1]=B[u];
    }
    free(A);
    free(B);
    return 0;
  }

  return 1;
}


int hyperbolic(query* const Q)
/*
  A FINIR

  Q->rep[u][0..2] = représentation implicite de u, c'est au plus trois
  pères. Le 3e père ne peut se produire que si p=3.

  rep[u][0]=successeur(u) sur le dernier niveau (cycle)
  rep[u][1]=parent(u) vers le niveau précédant (-1 si non défini)
  rep[u][2]=parent(u) vers le succ du niveau précédant (-1 si non défini)

*/
{
  switch(Q->code){

  case QUERY_END:
    free_graph(Q->G); Q->G=NULL;
    return free_rep(Q);

  case QUERY_ADJ:
    return adjacency_rep(Q);

  case QUERY_GRAPH:
    return graph_rep(Q);

  case QUERY_INIT:;
    int p=Q->param[0]; // p=taille des faces
    int k=Q->param[1]; // k=degré des sommets
    int h=Q->param[2]; // h=nombre de niveaux
    if((p<3)||(k<2)||(h<1)) RET_n(0);
    if(k==2) h=1;

    int t,c,u,i,m;
    int n2=p; // =nombre de sommets de degré 2
    int n3=0; // =nombre de sommets de degré 3
    int n4=0; // =nombre de sommets de degré 4
    Q->n=p;   // =nombre total de sommets au départ

    // calcule le nombre de sommets: pour chaque niveau, on compte le
    // nombre de sommets de degré 2, 3 ou 4. En général, les sommets
    // de degré 3 sont engendrés par chaque sommet du niveau
    // précédent. Et ceux de degré 2 sont engendrés par les chemins
    // entre les ces sommets de degré 3 consécutifs nouvellement
    // crées. Il faut ensuite tenir compte des cas particuliers. Pour
    // p=3, il faut fusionner le dernier et le premier sommets de
    // degré 3. Apparaît alors un sommet de degré 4. Pour k=3, il faut
    // tenir compte des sommets de degré 3 de la couche précédante qui
    // doivent être sautés. Le cas p=k=3 doit être géré différemment
    // encore.

    for(c=1;c<h;c++){ // pour chaque nouveau niveau
      t=n3+n2+n4; // total de la couche précédante
      u=n3;
      PRINT(n2);
      PRINT(n3);
      PRINT(n4);
      PRINT(t);
      printf("\n");
      if(t==0){ h=c; break; } // il n'y a plus de sommets
      n3=(k-2)*n2+(k-3)*n3+(k-4)*n4;
      if(p==3){ n3-=2*t,n4=t,n2=0; if(k==3) n3=1,n4=0; h=2; }
      else{ n2=n3*(p-3) - t; if(k==3) n2-=u; }
      Q->n += n2+n3+n4;
    }
    PRINT(h);
    PRINT(Q->n);

    Q->k=3; // pour adjacency_rep()
    ALLOC2(Q->rep,Q->n,3);
    for(u=0;u<Q->n;u++) Q->rep[u][1]=Q->rep[u][2]=-1; // aucun parent par défaut

    // cas très particulier
    if((p==3)&&(k==3)){ // cycle ou K_4
      Q->rep[0][0]=1; Q->rep[1][0]=2; Q->rep[2][0]=0;
      if(h>1){
        Q->rep[3][0]=-1;
        Q->rep[0][1]=Q->rep[1][1]=Q->rep[2][1]=3;
      }
      return 0;
    } // ici p>3 ou k>3

    int f=0; // f=1er sommet du nouveau niveau
    int d=0; // d=1er sommet du niveau précédent
    t=p;     // t=nouveau sommet

    for(c=0;c<h;c++){ // pour chaque nouveau niveau
      for(u=d;u<f;u++){ // parcourt les sommets u du niveau précédent
        // on détermine le parent du nouveau sommet t (par défaut il
        // n'en a pas), le cycle est déterminé dans un 2e temps par un
        // parcours complet du niveau (=cycle) crée
        m=k-4+(Q->rep[u][1]<0)+(Q->rep[u][2]<0); // m=k-2 ou k-3 ou k-4 suivant deg(u)
        for(i=0;i<m;i++){ // pour chaque nouveau sommet de degré 3
          Q->rep[t][1]=u; // t sommet de deg 3 et de parent u
          t += p-2; // prochain sommet de deg 3 (saute les sommets de deg 2)
        }
        if(m) t--;
      }
      // parcourt le nouveau niveau pour créer le cycle, NB: ici u=f
      for(;u<t;u++) Q->rep[u][0]=u+1;
      Q->rep[u-1][0]=f; // termine le cycle (évite des calculs de modulo)
      d=f; f=t; // met à jour (d,f) <- (f,t)
    }

    return 0;
  }

  return 1;
}


int NextDyck(int *X,int n)
/*
  Calcule le prochain mot de Dyck de longueur 2n contenu dans X (qui
  doit donc être un tableau de taille au moins 2n). Renvoie 1 ssi le
  dernier mot de Dyck a été atteint. Si n<0, alors X est initialisé au
  mot X=(10)^n.  Les mots sont énumérés selon le nombre croissant de 1
  consécutifs à gauche.  L'algorithme est celui de
  https://github.com/cassioneri/Dyck

  Pour n=4:

  10101010 10101100 10110010 10110100 10111000 11001010 11001100
  11010010 11010100 11011000 11100010 11100100 11101000 11110000

*/
{
  int const m=2*n-1;
  int y=0;
  int x=0;
  int i;

  if(n<0){
    x=1;
    y=-(n<<1);
    for(i=0;i<y;i++){ X[i]=x; x=1-x; }
    return (y==2);
  }

  for(i=m;i>0;i--)
    if(X[i]){
      if(X[i-1]) x++;
      else{
        X[i-1]=1;
        X[i]=0;
        for(y=y-x;y!=0;y--) X[++i]=0;
        while(i<m){
          X[++i]=1;
          X[++i]=0;
        }
        return 0;
      }
    }else y++;

  return 1; /* dernier mot atteint */
}


int flip(query* const Q)
/*
  Q->rep[i] = mot de Dyck = [ 1 0 1 1 0 0 ]. Ici n est le nombre de 1
  du mot = Q->param[0]-2 = 3.  Le mot représente un arbre binaire
  complet (chaque noeud interne à deux fils exactement). On obtient le
  codage de l'arbre en mot de Dyck par un parcours DFS et en écrivant
  1 si l'arête parcouru mène à un fils gauche et 0 si elle mène à un
  fils droit. On écrit rien lorsqu'on parcourt les arêtes vers le
  père.

  Rotation sur le noeud x:

               B   C                      A   B
                \ /                        \ /
             A   o           ->             o   C
              \ /                            \ /
               x                              x

  U=[... 1 A 0 1 B 0 C ...]  ->  V=[... 1 1 A 0 B 0 C ...]

  Algorithme d'adjacence entre les mots U et V:

  1. On cherche le plus grand suffixe commun. Soit i la position telle
     que U[i]<>V[i] et U[i+1...2n-1] = V[i+1...2n-1]. Pour cela on
     remonte de 2n-1 jusqu'à la première différence.

  2. On échange éventuellement U et V de sorte que U[i]=1 et V[i]=0.

  3. On essaye de lire [... 1 A 0 ...] dans V à partir de i et dans U
     à partir de i-1, toujours selon les indices décroissant. En même
     temps qu'on vérifie que V[i]=U[i-1], on calcule la hauteur h avec
     +1 si V[i]=0 et -1 si V[i]=1 (car on lit le mot à l'envers). On
     s'arête dès que h<0. Soit i l'indice dans V où h<0 pour la
     première fois.

  4. On vérifie alors que V[j-1]=1, puis que U[0..j-2]=V[0..j-2]. On
     conclut que U et V sont adjacents.

  https://fr.wikipedia.org/wiki/Nombre_de_Catalan#Chemins_sous-diagonaux_dans_le_carr.C3.A9
  https://en.wikipedia.org/wiki/Tree_rotation
*/
{
  switch(Q->code){

  case QUERY_END:
    return free_rep(Q);

  case QUERY_NAME:
    name_vector(Q->name,Q->rep[Q->i],2*(Q->param[0]-2),"","",1,"%i");
    return 0;

  case QUERY_INIT:;
    int n,t,u;
    /* calcule Q->n = Catalan(n), n+2 sommets */
    n=Q->param[0]-2;
    if(n<=0) RET_n(0);
    t=(n<<1); /* t=2n */
    SET_n(Binom(t,n)/(n+1));
    ALLOC2(Q->rep,Q->n,t);
    NALLOC(int,X,t);
    NextDyck(X,-n); /* initialise le 1er mot */
    t *= sizeof(int);
    for(u=0;u<Q->n;u++){
      bcopy(X,Q->rep[u],t); /* copie le mot de Dyck courrant vers Q->rep[u] */
      NextDyck(X,n); /* calcule le mot suivant */
    }
    free(X);
    return 0;

  case QUERY_ADJ:;
    int* U=Q->rep[Q->i];
    int* V=Q->rep[Q->j];
    int h=1; /* hauteur de [ ... 1 A 0 ... ] */
    int k=2*(Q->param[0]-2)-1; /* k=dernière position de U ou V */

    /* calcule suffixe */
    while(U[k]==V[k]) k--;
    if(V[k]) SWAP(U,V); /* échange U et V */

    /* k=position du 0 dans V */
    while((V[k]==U[k-1])&&(h>0)) h += 1-2*V[--k];

    /* problème ? */
    if((V[--k]==0)||(h>0)) RET_a(0);

    /* préfixe */
    while((k>=0)&&(U[k]==V[k])) k--;
    RET_a((k<0));
  }

  return 1;
}


int linegraph(query* const Q)
/*
  Chaque sommet i possède 2 couleurs prises dans [0,k[. Les sommets i
  et j sont adjacents si une couleur de l'un est une couleur de
  l'autre.  Utilise Q->rep[u][0..1] pour la représentation des
  couleurs du sommet u.
*/
{
  switch(Q->code){

  case QUERY_NAME:
    sprintf(Q->name,"(%i,%i)",Q->rep[Q->i][0],Q->rep[Q->j][1]);
    return 0;

  case QUERY_END:
    return free_rep(Q);

  case QUERY_INIT:
    SET_n(Q->param[0]);
    int u,k=Q->param[1];
    if(k<=0) RET_n(0);
    ALLOC2(Q->rep,Q->n,2);
    for(u=0;u<Q->n;u++){
      Q->rep[u][0]=randomu(k);
      Q->rep[u][1]=randomu(k);
    }
    return 0;

  case QUERY_ADJ:
    RET_a(
          ((Q->rep[Q->i][0]==Q->rep[Q->j][0])||(Q->rep[Q->i][0]==Q->rep[Q->j][1])||
           (Q->rep[Q->i][1]==Q->rep[Q->j][0])||(Q->rep[Q->i][1]==Q->rep[Q->j][1]))
          );
  }

  return 1;
}


int ringarytree(query* const Q)
/*
  Utilise i<j.

  Le sommet i est un chemin P(i)=x_1,x_2,... allant de la racine (=0)
  à i, chaque lettre x_t est le numéro du fils, numéro dans [0,r[ pour
  la racine et dans [0,k[ pour les autres noeuds internes. P(0)={} est
  vide.

  Principe: on calcule P(i) et P(j) en parallèle, lettre par lettre,
  et on décide de l'adjacence de i-j, avec i<j, si:

  - si p=0 (seulement connexion dans l'arbre): P(j)=P(i),x
    c'est-à-dire que P(j) contient une seule lettre supplémentaire par
    rapport à P(i)

  - si p=1 (p=0 et chemin entre noeuds de même niveau):
    P(i)=C,x_1,...,x_k
    P(j)=C,y_1,...,y_k
    y_1=1+x_1
    y_t=0 et x_t=k-1 pour tout t>1

  - si p=2 (p=1 et cycle entre noeuds de même niveau):
    x_1=0 et y_1=r-1 ou k-1 (suivant si C={} ou pas)
    x_t=0 et y_t=k-1 pour tout t>1

*/
{
  int h=Q->param[0];
  int const k=Q->param[1];
  int const r=Q->param[2];

  switch(Q->code){

  case QUERY_INIT: /* calcule Q->n */
    if((h<0)||(k<0)||(r<0)) RET_n(0);
    if((h==0)||(r==0)){ Q->n=1; return 0; }
    if(k==0) Q->param[0]=h=1; /* si k=0 et h>0, alors la hauteur est 1 */
    if(k<=1) Q->n=1+r*h;
    else{ /* ici k>1, h>0 et r>0 */
      int t; /* taille sous-arbre = 1+r+r^2+...+r^{h-1} = (r^h-1)/(k-1) */
      for(t=0,Q->n=1;t<h;t++) Q->n *= k; /* après cette boucle, Q->n=r^h */
      Q->n=1+r*(Q->n-1)/(k-1); /* Q->n=racine + r x (taille sous-arbre) */
    }
    return 0;

  case QUERY_NAME:
    if(Q->i==0) strcpy(Q->name,"ε"); // pour la racine
    else{
      int d=r;    /* d=nombre de fils de la racine de T, d=r puis d=k */
      int t=Q->n; /* t=taille des fils */
      int p=0;    /* nombre de caractères écrit dans Q->name */
      int const v=(max(k,r)>10); /* vrai ssi il faut une virgule */
      VIDE(Q->name);
      while(Q->i>0){
        Q->i--;t--;t/=d;
        p+=sprintf(Q->name+p,"%i",Q->i/t); /* écrit le numéro du fils f=i/t */
        if(p>NAMEMAX) Erreur(17);
        Q->i%=t;
        d=k; /* maintenant d=k */
        if((v)&&(Q->i>0)) p+=sprintf(Q->name+p,","); /* ajoute une "," */
      }
    }
    return 0;

  case QUERY_ADJ:;
    /* calcule le préfixe commun de P(i) et P(j) */
    int const p=Q->param[3]; /* p=0,1,2 */
    int x=Q->i,y=Q->j;/* copies de i et j, NB: x<y */
    int t=Q->n; /* t=taille de T, l'arbre où x et y sont */
    int d=r;    /* d=nombre de fils de la racine de T, d=r puis d=k */
    int fx,fy;

    /* ici x et y sont dans un arbre T de taille t ayant d fils. La
       taille des fils de T est t'=(t-1)/d. Pour trouver le fils fx de
       T contenant x il suffit de faire (x-1)/t'. Le suffixe de x dans
       ce nouveau sous-arbre est alors (x-1)%t'. */

    fx=fy=0;

    /* tant que x et y sont tout deux dans T (ils viennent du même
       fils fx=fy, et aucun d'eux n'est la racine de T: on calcule
       alors leurs fils fx et fy et met à jour la nouvelle taille de T
       ainsi que le suffixe de x et y dans ce nouveau T. */

    while((fx==fy)&&(x>0)&&(y>0)){
      x--,y--,t--; /* on enlève la racine de T */
      t/=d; /* t=taille des fils de T */
      fx=x/t,fy=y/t; /* fils des sous-arbres de x et de y */
      x%=t,y%=t; /* suppression du préfixe de x et de y */
      d=k; /* maintenant d=k */
    }

    /*
      Ici la situation est la suivante: x et y sont dans des
      sous-arbres isomorphes à T de taille t, dans les sous-arbres des
      fils fx et fy. Chacun de ces sous-arbres a d fils. Si fx=fy
      c'est que x est la racine (x=0) car y=0 est impossible puisque
      x<y.

                       o
                   fx / \ fy
                     o   o
                    / \ / \
                     x   y

    */

    /* fx=fy: x et y sont dans le même arbre T */
    if(fx==fy) RET_a(((y-1)%((t-1)/d)==0)); /* y fils de x ? */
    if(p<=0) RET_a(0);

    /* fx<>fy: x et y sont dans des sous-arbres différents */

    /* si 1er et dernier sous-arbres (voisins dans le cycle), on échange x et y */
    if((p==2)&&(fx==0)){
      int const b=(t==(Q->n-1)/r)? r:k; /* fx,fy fils de niveau 1 ou > 1 ? */
      if(fy==b-1){ SWAP(x,y); fy=1; }
    }

    if(fy-fx>1) RET_a(0); /* sous-arbres qui ne sont pas voisins */

    /* x et y sont dans des sous-arbres voisins, chacun de taille t */

    for(;;){
      if((x==0)&&(y==0)) RET_a(1); /* racines voisines */
      if((x==0)||(y==0)) RET_a(0); /* pas même niveau */
      x--,y--,t--,t/=k,fx=x/t,fy=y/t,x%=t,y%=t; /* met à jour x,y,t,fx,fy */
      if((fx!=0)&&(fy!=k-1)) RET_a(0); /* il faut x fils 0 et y fils d-1 */
    }
    return 0;
  }

  return 1;
}


int n_rectree(int const h,int const *f,int const d){
/*
  Fonction auxiliaire pour rectree() renvoyant le nombre t[h] de
  sommets d'un arbre de hauteur h, chaque fils f_i étant un arbre
  hauteur h-f[i], pour i=0..d-1.

  Cette fonction utilise une technique de mémorisation qui fait que le
  temps de calcul est en O(h+d), ce qui en général est bien plus petit
  que le nombre final de sommets de l'arbre, soit t[h]. Si f=NULL,
  alors le tableau static interne t[] est libéré. Et dans ce cas la
  fonction renvoie 0.
*/
  static int *t=NULL;
  static int hmax=-1; // hauteur max = taille-1 de t[]
  int i;

  if(f==NULL){ free(t); hmax=-1; return 0; }
  if(h<0) return 1;

  if(h>hmax){ // il faut agrandir le tableau existant
    REALLOC(t,h+1);
    for(i=hmax+1;i<=h;i++) t[i]=1;
    hmax=h;
  }
  if((h>0)&&(t[h]==1)) for(i=0;i<d;i++) t[h] += n_rectree(h-f[i],f,d);
  return t[h];
}


int rectree(query* const Q)
/*
  Utilise i<j.

  param[]={ d+2, h, f_1, ..., f_d }.

  Principe: on route vers i dans l'arbre à partir de la racine, puis
  une fois atteint (c'est-à-dire que i se retrouve à la racine du
  sous-arbre le contenant), on vérifie si j est un fils de i. Pour
  cela, on s'appuye sur n_rectree(p-f[k],...) donnant le nombre de
  sommets du sous-arbre k de i, et où p est la profondeur de l'arbre
  moins celle de i. La complexité pour l'adjacence est de O(hd).

  Le nom du sommet i est un mot représentant le chemin P(i) =
  a_1,a_2,...,a_h allant de la racine (=0) à i, chaque lettre a_t est
  le numéro du fils que l'on prend dans l'ordre pour atteindre
  i. C'est un numéro dans [0,d[. Si i=0, alors P(i)={} est vide.
*/
{
  int const d=Q->param[0]-1;
  int const h=Q->param[1];
  int const *f=Q->param+2;
  int i,s,x,y,n,p=h;

  switch(Q->code){

  case QUERY_INIT: /* calcule Q->n */
    if((h<0)||(d<0)) RET_error(6); // il faut h>=0 et d>=0
    for(i=0;i<d;i++) if(f[i]<=0) RET_error(6); // il faut f[i]>0
    RET_n(n_rectree(h,f,d));

  case QUERY_NAME: // nom du sommet i
    if(Q->i==0) strcpy(Q->name,"ε"); // pour la racine
    else{
      VIDE(Q->name); // name=""
      int t=0; // taille du nom de i
      y=(d>10); // vrai ssi il faut des virgules pour name
      x=Q->i; // x = copie du sommet i
      while(x>0){
        x--;
        for(i=s=0;i<d;i++){ // parcourt les fils
          n=n_rectree(p-f[i],f,d); // taille du fils i
          if((s<=x)&&(x<s+n)){ // x est dans le le fils i
            t += sprintf(Q->name+t,"%i",i); // écrit le numéro du fils i
            if(t>NAMEMAX) Erreur(17); // nom trop long
            x -= s;
            p -= f[i]; // hauteur du fils i
            if((y)&&(x>0)) t += sprintf(Q->name+t,","); // ajoute une ","
            break; // sort du for(i=...)
          }
          s += n; // mise à jour de la somme des tailles des fils
        }
      }
    }
    return 0;

  case QUERY_ADJ:;
    /* calcule le préfixe commun de P(i) et P(j) */
    x=Q->i, y=Q->j;/* copies de i et j, NB: x<y */

    for(;;){ // p = profondeur de l'arbre
      y--; // y est dans l'un des sous-arbres
      if(x==0){ // x est la racine
        for(i=s=0;i<d;i++){
          if(y==s) RET_a(1); // y fils i de x
          s += n_rectree(p-f[i],f,d); // taille du fils i
        }
        RET_a(0); // y n'est pas un fils de x
      }
      x--; // x est dans l'un des sous-arbres
      for(i=s=0;i<d;i++){ // trouver le sous-arbre contenant x
        n=n_rectree(p-f[i],f,d); // taille du fils i
        if((s<=x)&&(x<s+n)){ // x est dans le le fils i
          x -= s, y -= s; // renumérote x,y à partir de s
          if(y>=n) RET_a(0); // y est dans un sous-arbre différent
          // x et y sont dans le même sous-arbre, le fils i
          p -= f[i]; // hauteur du fils i
          break; // sort du for(i=...)
        }
        s += n; // mise à jour de la somme des tailles des fils
      }
    }
  }

  return 1;
}


int rarytree(query* const Q)
/*
  Utilise Q->rep[0] pour le père. Les sommets sont numérotés selon un
  DFS modifié: on pose les fils avant la récursivité (voir Dyck()).
*/
{
  switch(Q->code){

  case QUERY_END:
    free_graph(Q->G); Q->G=NULL;
    return free_rep(Q);

  case QUERY_ADJ:
    return adjacency_rep(Q);

  case QUERY_GRAPH:
    return graph_rep(Q);

  case QUERY_INIT:;
    int const n=Q->param[0]; if(n<=0) RET_n(0);
    int const z=Q->param[2]; if((z!=0)&&(z!=1)) RET_n(0); // z=0 ou 1
    int b=Q->param[1]; if(b<2) RET_n(0);
    int *B=Dyck(NULL,n,b-1,DYCK_KTREE); // B=arbre b-aire aléatoire avec n noeuds internes
    SET_n(b*n+1+z);
    Q->k=1; // pour adjacency_rep()
    ALLOC2(Q->rep,Q->n,1); // représentation implicite
    for(b=0;b<Q->n-z;b++) Q->rep[b][0]=B[b]; // copie l'arbre B dans Q->rep, |B|=N-z
    free(B);
    if(z) Q->rep[Q->n-1][0]=0; // le dernier sommet pointe vers la racine 0
    return 0;
  }

  return 1;
}


int ktree(query* const Q)
/*
  Q->rep[i][0...k[ sont les k pères du sommet i. Cette fonction
  utilise un 3e paramètre caché, Q->param[2] qui vaut 0, 1 ou 2
  suivant s'il faut générer un arbre aléatoire (ktree), un chemin
  (kpath) ou un étoile (kstar).
*/
{
  switch(Q->code){

  case QUERY_END:
    free_graph(Q->G); Q->G=NULL;
    return free_rep(Q);

  case QUERY_ADJ:
    return adjacency_rep(Q);

  case QUERY_GRAPH:
    return graph_rep(Q);

  case QUERY_INIT:; /* calcule Q->n et Q->rep[i][0..k[ */
    int const n=Q->param[0];
    int const k=Q->param[1];
    if((k<0)||(n<=k)) RET_n(0);
    SET_n(n);

    int t,p,w,x,y,*T;
    if(Q->param[2]==0) T=Dyck(NULL,Q->n-k-1,1,DYCK_TREE); /* arbre de n-k noeuds */
    if(Q->param[2]==1) ALLOCZ(T,Q->n-k,_i-1); /* chemin de n-k noeuds */
    if(Q->param[2]==2) ALLOCZ(T,Q->n-k,0); /* une étoile à n-k noeuds */
    Q->k=k; // pour adjacency_rep()
    ALLOC2(Q->rep,Q->n,k); // représentation implicite

    /* Chacun des k+1 sommets de la racine (numéros de 0 à k) ont pour
       pères tous les autres sommets (=> clique) */

    for(t=0;t<=k;t++) /* pour les k+1 sommets */
      for(p=0;p<k;p++) /* pour les k pères 0..k-1 */
        Q->rep[t][p]=(t+p+1)%(k+1); /* il faut sauter t */

    /* On utilise le fait que les noeuds de T forment un DFS. En
       traitant les sommets dans l'ordre on est sûr que le père est
       déjà traité */

    for(t=k+1;t<Q->n;t++){ /* on démarre à k+1, les k+1 sommets de la racine sont
                              déjà traités, tout sommet a donc une racine */
      p=T[t-k]; /* p=noeud père du sommet t du graphe */
      w=randomu(k+1); /* indice d'un des sommets du noeud père qui ne sera pas choisi */
      p += k; /* p=nom réel du père dans le graphe */
      Q->rep[t][0]=p; /* remplit avec le père lui-même */
      x=0; /* x=indice des pères pour Q->rep[p], x=0..k-1 */
      y=(w>0); /* y=prochain indice des pères pour Q->rep[t]. Si w=0 on
                  saute le père */
      while(x<k){
        Q->rep[t][y++]=Q->rep[p][x++];
        if(w==x) y--;
      }
    }

    free(T);  /* libère l'arbre */
    return 0;
  }

  return 1;
}


int apollonian(query* const Q)
/*
  Utilise Q->rep pour la représentation implicite, Q->rep[i][0..2]
  sont les 3 pères du sommet i. On pourrait factoriser avec polygon().
*/
{
  switch(Q->code){

  case QUERY_END:
    free_graph(Q->G); Q->G=NULL;
    return free_rep(Q);

  case QUERY_ADJ:
    return adjacency_rep(Q);

  case QUERY_GRAPH:
    return graph_rep(Q);

  case QUERY_INIT: /* calcule Q->n et Q->rep[i][0..2] */
    Q->n=Q->param[0]; if(Q->n<4) RET_n(0); /* il faut au moins 4 sommets */
    int const n=Q->n-3; /* n=nombre de sommets internes */
    int const m=3*n+1; /* nombre de sommets de l'arbre ternaire */
    int *P=Dyck(NULL,n,2,DYCK_KTREE); /* arbre ternaire à n sommets internes */

    /*
      Principe de la construction. On part d'un arbre ternaire à n
      sommets internes (dont la racine), comme dans rarytree(). La
      racine correspond à un K_4 dont le centre est le sommet 3. Puis
      le k-ième noeud interne de l'arbre (donc qui n'est pas une
      feuille) correspond à un nouveau K_4 dont le centre est un
      nouveau sommet numéroté k et qui est connecté à un triangle
      parent. Il y en a trois possibles suivant que le numéro du fils
      où l'on est.

                             0          3    (=triangle:012, centre:3)
                            /|\        /|\
                           1 2 3      4 . .  (=triangle:301, centre:4)
                          /|\        /|\
                         4 5 6      . 5 .    (=triangle:401, centre:5)
                          /|\        /|\
                         7 8 9      . . .

        P = [-,0,0,0,1,1,1,5,5,5] (= père dans l'arbre)
        C = [3,4,-,-,-,5,-,-,-,-] (= centre des triangles des sommets internes de l'arbre)

    */

    Q->k=3; // pour adjacency_rep()
    ALLOC2(Q->rep,Q->n,3); /* représentation implicite */
    int u,p,c;

    /* calcule C[u]=numéro du centre du triangle ou 0 si feuille, pour
       tout noeud u de l'arbre */

    NALLOC(int,C,m);
    for(u=1;u<m;u++) C[u]=0,C[P[u]]=1; /* par défaut u est une feuille, et son père non */
    C[0]=c=3; /* racine = centre 3 */
    for(u=1;u<m;u++) if(C[u]) C[u]=++c; /* met le numéro de centre */

    for(u=0;u<4;u++)   /* pour le premier tirangle */
      for(c=0;c<3;c++) /* pour les 3 fils de chaque sommet du K_4 */
        Q->rep[u][c]=(u+c+1)%4;

    /* on calcule le triangle Q->rep[c], pour chaque centre c=3...N.
       Q->rep[c][0..2] représente le triangle dont le centre est c */

    for(u=1;u<m;u++){ /* on parcourt les noeuds de l'arbre */
      c=C[u];
      if(c){ /* si u est un noeud interne */
        p=C[P[u]]; /* p=centre du père de u dans l'arbre */
        Q->rep[c][0]=p; /* un sommet du triangle est le centre */
        Q->rep[c][1]=Q->rep[p][u%3]; /* on en prend deux autres parmis le triangle du père */
        Q->rep[c][2]=Q->rep[p][(u+1)%3]; /* en fonction du numéro du fils -> u%3 */
      }
    }

    free(C);
    free(P);
    return 0;
  }

  return 1;
}


int polygon(query* const Q)
/*
  Utilise Q->rep pour la représentation implicite. Chaque sommet u
  possède 2 pères: Q->rep[u][0] et Q->rep[u][1].

  La construction est similaire à apollonian(), avec un arbre binaire
  au lieu de ternaire, les K_3 remplaçant les K_4. On pourrait
  factoriser polygon() et apollonian() en passant en paramètre un
  booléen, via Q->param[2] par exemple: 0 pour polygon() et 1 pour
  apollonian(). Pas clair qu'on puisse encore généraliser cette
  construction où apollonian() et polygon() seraient des instances.
*/
{
  switch(Q->code){

  case QUERY_END:
    free_graph(Q->G); Q->G=NULL;
    return free_rep(Q);

  case QUERY_ADJ:
    return adjacency_rep(Q);

  case QUERY_GRAPH:
    return graph_rep(Q);

  case QUERY_INIT: /* calcule Q->n et Q->rep[i][0..1] */
    Q->n=Q->param[0]; if(Q->n<3) RET_n(0);
    Q->k=2; // pour adjacency_rep()
    ALLOC2(Q->rep,Q->n,2); /* chaque sommet a deux pères */
    int u,c,p;
    int const n=Q->n-2; /* n=nombre de sommets internes de l'arbre binaire */
    int const m=2*n+1; /* m=nombre total de sommets de l'arbre */
    int *T=Dyck(NULL,n,1,DYCK_KTREE); /* calcule un arbre binaire aléatoire T */

    /* Principe: on parcourt T selon un parcours en profondeur
       modifié, on pose les deux fils avant la récursion.

       Dans l'exemple ci-dessous, la racine correspond au triangle
       (0,a,b). Puis, le fils gauche interne (=1) correspond au
       triangle (1,0,a). Le fils gauche interne 4 correspond au
       triangle (4,1,0). Les autres sommets feuilles ne correspondent
       à aucun triangle. Dans le graphe, les numéros des sommets sont
       décalés de +2.

                             0
                            / \            a───b      0───1
                           1   2          / \ /      / \ /
                          / \            1───0      3───2
                         3   4            \ /        \ /
                            / \            4          4
                           5   6

       Plus précisément, à chaque nouveau fils u>0 de T qui est un
       fils interne on associe un nouveau sommet c du graphe, un coin
       du triangle. Si u est un fils gauche de v=T[u] alors on
       connecte c aux sommets v et Q->rep[v][0] de G. Si u est un fils
       droit, on connecte c aux sommets v et Q->rep[v][1]. La parité d'un
       noeud détermine s'il s'agit d'un fils droit ou gauche.

        T = [-,0,0,1,1,4,4] (= père dans l'arbre)
        C = [2,3,-,-,4,-,-] (= derniers sommets des triangles des noeuds
                               internes de l'arbre, "-" si c'est une feuille)
    */

    NALLOC(int,C,m);
    for(u=1;u<m;u++) C[u]=0,C[T[u]]=1; /* par défaut u est une feuille, et son père non */
    C[0]=c=2; /* dernier sommet du triangle de la racine */
    for(u=1;u<m;u++) if(C[u]) C[u]=++c; /* met le numéro de centre */

    Q->rep[0][0]=Q->rep[0][1]=0;    /* le sommet 0 n'a aucun père */
    Q->rep[1][0]=-1,Q->rep[1][1]=0; /* le sommet 1 a un seul père, 0 */
    Q->rep[2][0]=0,Q->rep[2][1]=1;  /* le sommet 2 a pour pères 0 et 1 */

    for(u=1;u<m;u++){ /* on parcourt les noeuds de l'arbre */
      c=C[u];
      if(c){ /* si u est un noeud interne */
        p=C[T[u]]; /* p=centre du père de u dans l'arbre */
        Q->rep[c][0]=p;
        Q->rep[c][1]=Q->rep[p][u%2];
      }
    }

    free(C);
    free(T);
    return 0;
  }

  return 1;
}


int treep(query* const Q)
/*
  Utilise Q->wrap. Q->wrap[i] = père de i dans l'arbre.  Les feuilles
  de cet arbre sans sommet de degré deux sont les sommets de numéro <
  p.
*/
{
  int *P=Q->wrap; /* raccourci pour Q->wrap */
  switch(Q->code){

  case QUERY_END:
    if(Q->n>0) free(P);
    return 0;

  case QUERY_INIT:;
    int const p=Q->param[0]; /* p=#feuilles */
    if(p<3) RET_n(0);
    ALLOC(P,(p<<1)-1); /* wrap[] = 1 tableau d'au plus 2p-2 entiers */

    /*
      Principe du calcul d'un arbre aléatoire à p feuilles et sans
      sommets de degré deux.

      L'idée est de construire l'arbre à partir des feuilles en
      déterminant le père de ces sommets, tout en garantissant qu'un
      sommet interne soit bien de degré au moins deux (sans son père).

      Soit A la liste des sommets qui n'ont encore pas de père. Cette
      liste de taille au plus p contient initialement toutes les
      feuilles: A={0,1,...,p-1}. Tant que |A|>2 on répète la procédure
      suivante:

      1. On tire un tableau aléatoire R de taille |A| entiers >=0 dont
         la somme fait |A| et possédant au moins une valeur > 1. Pour
         cela on fixe une case aléatoire à 2 puis on répète |A|-2 fois
         R[randomu(|A|)]++.

      2. Puis on détermine les pères de certains sommets de A en
         fonction de R. L'idée est que si R[k]>1, alors les sommets
         A[u]...A[u+R[k]-1] vont recevoir le même père, un nouveau
         sommets crée et réinjecté à la liste A. Plus précisément, on
         parcourt séquentiellement R. Si R[k]=0, alors on passe
         simplement à k+1 sans rien faire d'autre. Si R[k]=1, on
         maintient A[u] dans la liste A on passe au prochain sommet
         u+1 de A. Le père du sommet A[u] n'est alors toujours pas
         fixé. Par contre, si R[k]>1, alors on crée un nouveau sommet
         v que l'on ajoute à la fin de la liste A, et les R[k] sommets
         A[u]...A[u+R[k]-1] ont alors tous pour père le sommet v.

      Lorsque |A|<=2 on ne rajoute plus aucun sommet, et le nombre de
      sommets N est alors déterminé. On fixe alors que le sommet A[0]
      est racine. Si |A|=2 alors le père de A[1] est fixé à A[0]. Il
      n'est pas possible d'avoir |A|=0 car tout regroupement de sommet
      crée au moins un nouveau sommet dans père (et donc ajouté à A).

      Une complexité de O(p^2) est possible car |A| diminue seulement
      d'une unité si à chaque étape R ne contient qu'une seule valeur
      > 1. Cependant, en moyenne O(log(p)) étapes suffisent, soit
      O(p*log(p)) en tout, car il est facile de voir que R contient
      une fraction de |A| valeurs > 2. (Dans la représentation unaire
      de R il y a n/2 blocks et la moitié sont de longueur > 2.) Et
      pour chacun de tels blocks tous sauf 1 seront enlevé de A.
    */

    int t;
    NALLOCZ(int,A,p,_i); /* tableau des sommets actifs */
    NALLOC(int,R,p); /* tableau des valeurs random */
    int u; /* u=indice dans A du prochain sommet actif */
    int q; /* q=indice dans A du prochain nouveau sommet actif, q<=u */
    int k; /* k=indice dans R, k>=u */
    int a; /* a=taille de A, a<=p */
    Q->n=a=p; /* Q->n=nb courant de sommets dans le graphe, Q->n>=p */

    while(a>2){
      for(k=0;k<a;R[k++]=0); /* tableau R à zéro */
      R[randomu(a)]=2; /* met un "2" quelque part */
      for(k=2;k<a;k++) R[randomu(a)]++; /* incrémente a-2 fois des positions de R */
      for(k=u=q=0;k<a;k++){ /* parcourt les valeurs de R */
        if(R[k]==0) continue;
        if(R[k]==1) { A[q++]=A[u++]; continue; }
        t=u+R[k]; /* ici t>=2 */
        for(;u<t;u++) P[A[u]]=Q->n; /* P[A[u]]=père de A[u]=nouveau sommet */
        A[q++]=Q->n++; /* un sommet de plus, et un nouveau actif de plus */
      }
      a=q; /* nouvelle taille de A=nb de nouveaux sommets actifs */
    }

    P[A[0]]=-1;
    if(a==2) P[A[1]]=A[0];

    free(A);
    free(R);
    REALLOC(P,Q->n); /* recalibrage du tableau */
    Q->wrap=P; /* met à jour Q->wrap */
    return 0;

  case QUERY_ADJ:
    RET_a(((P[Q->i]==Q->j)||(P[Q->j]==Q->i))); /* arbre */
    return 0;
  }

  return 1;
}


int halin(query* const Q)
/*
  Utilise treep().
*/
{
  int const p=Q->param[0]; /* p=#feuilles */
  if((Q->code==QUERY_ADJ)&&(Q->i<p)&&(Q->j<p)) /* cycle */
    RET_a(((Q->j==((Q->i+1)%p))||(Q->i==((Q->j+1)%p))));

  return treep(Q); /* arbre */
}


int permutation(query* const Q)
/*
  Utilise wrap, wrap[i] = permutation du sommet i.
*/
{
  switch(Q->code){

  case QUERY_END:
    if(Q->n>0) free(Q->wrap);
    return 0;

  case QUERY_NAME:
    sprintf(Q->name,"(%i,%i)",Q->i,Q->wrap[Q->i]);
    return 0;

  case QUERY_INIT: /* permutation aléatoire de [0,n[ dans Q->wrap */
    SET_n(Q->param[0]);
    ALLOCZ(Q->wrap,Q->n,_i);
    Permute(Q->wrap,Q->n);
    return 0;

  case QUERY_ADJ:
    RET_a(((Q->i-Q->wrap[Q->i])*(Q->j-Q->wrap[Q->j])<0));
  }

  return 1;
}


int interval(query* const Q)
/*
  A chaque sommet i correspond un intervalle [a,b] de [0,2n[, avec
  a=Q->rep[i][0] et b=Q->rep[i][1].
*/
{
  switch(Q->code){

  case QUERY_END:
    return free_rep(Q);

  case QUERY_NAME:
    sprintf(Q->name,"[%i,%i]",Q->rep[Q->i][0],Q->rep[Q->i][1]);
    return 0;

  case QUERY_INIT:
    SET_n(Q->param[0]);
    int const m=(Q->n<<1);
    int k,x;

    /* génère un intervalle Q->rep[k] pour k, [a,b] dans [0,2n[ avec a<=b */
    ALLOC2(Q->rep,Q->n,2);
    for(k=0;k<Q->n;k++){
      x=randomu(m);
      Q->rep[k][0]=x;
      Q->rep[k][1]=x+randomu(m-x);
    }
    return 0;

  case QUERY_ADJ:
    RET_a(
          ((Q->rep[Q->i][0]<=Q->rep[Q->j][0])&&(Q->rep[Q->j][0]<=Q->rep[Q->i][1])) ||
          ((Q->rep[Q->i][0]<=Q->rep[Q->j][1])&&(Q->rep[Q->j][1]<=Q->rep[Q->i][1])) ||
          ((Q->rep[Q->j][0]<=Q->rep[Q->i][0])&&(Q->rep[Q->i][1]<=Q->rep[Q->j][1]))
          );
  }

  return 1;
}


int circle(query* const Q)
/*
  Graphe d'inclusion d'intervalle de [0,2n[, avec a=Q->rep[i][0] et
  b=Q->rep[i][1].
*/
{
  if(Q->code==QUERY_ADJ)
    RET_a(
          ((Q->rep[Q->i][0]<=Q->rep[Q->j][0])&&(Q->rep[Q->j][1]<=Q->rep[Q->i][1])) ||
          ((Q->rep[Q->j][0]<=Q->rep[Q->i][0])&&(Q->rep[Q->i][1]<=Q->rep[Q->j][1]))
          );
  return interval(Q);
}


int sat(query* const Q)
/*
  Utilise: i<j.

  [0,2n[: les variables positives et négatives
  [2n+t*k,2n+(t+1)*k[: t-ème clique de taille k

  Chaque sommet-clause t est connecté à une variable (positive ou
  négative) aléatoire stockée dans Q->rep[t][0].
*/
{
  int const n=Q->param[0];
  int const m=Q->param[1];
  int const k=Q->param[2];
  int const n2=(n<<1);
  int t;

  switch(Q->code){

  case QUERY_END:
    return free_rep(Q);

  case QUERY_INIT:
    if((n<1)||(m<1)||(k<1)) RET_n(0);
    SET_n(n2+m*k);
    ALLOC2(Q->rep,Q->n,1);
    for(t=n2;t<Q->n;t++) Q->rep[t][0]=randomu(n2);
    return 0;

  case QUERY_ADJ:
    if(Q->j<n2) RET_a(((Q->j==Q->i+1)&&(Q->j&1))); /* i-j et j impaire */
    if(Q->i>=n2) RET_a((Q->j-Q->i<=k)); /* i et j dans la même clique ? */
    RET_a((Q->rep[Q->j][0]==Q->i)); /* i dans le matching et j dans une clique */
  }

  return 1;
}


int gpetersen(query* const Q)
/*
  Utilise i<j.
  u_i dans [0,n[ et v_i dans [n,2n[, Q->n=2n.
*/
{
  int const n=Q->param[0];
  int const r=Q->param[1];
  switch(Q->code){

    case QUERY_NAME:
      sprintf(Q->name,"%c%i",(Q->i<n)?'u':'v',Q->i%n);
      return 0;

    case QUERY_INIT:
      RET_n(2*n);

    case QUERY_ADJ:
      /* u_i-v_i */
      if(Q->j==Q->i+n) RET_a(1);

      /* sinon, cas fréquent, pas d'arête entre u_i et v_j */
      if((Q->i<n)&&(n<=Q->j)) RET_a(0);

      /* u_i-u_{i+1 mod n}, ici i<j<n */
      if(Q->i<n) RET_a((Q->j==(Q->i+1)%n)||(Q->i==(Q->j+1)%n));

      /* v_i-v_{i+r mod n} */
      /* ici i,j<n mais j<i possible*/
      RET_a((Q->j-n==(Q->i+r)%n)||(Q->i-n==(Q->j+r)%n));
  }

  return 1;
}


int antiprism(query* const Q)
{
  if(Q->code==QUERY_ADJ)
    if(Q->j==Q->param[0]+(Q->i+1)%Q->param[0]) RET_a(1);
  return gpetersen(Q);
}


int deltohedron(query* const Q)
/*
  Utilise i<j.
  Les sommets de [0,n[ forme le cycle avec n=Q->param[0].
*/
{
  int const n=Q->param[0];
  switch(Q->code){

  case QUERY_INIT:
    if(n<=0) RET_n(0);
    RET_n(n+2);

  case QUERY_ADJ:
    RET_a(( (Q->j==(Q->i+1)%n) ||
              ((Q->j==n-1)&&(Q->i==0)) ||
              ((Q->j==n)&&((Q->i&1)==0)) ||
              ((Q->j==n+1)&&((Q->i&1)==1)) )
            );
  }

  return 1;
}


int helm(query* const Q)
/*
  Utilise i<j.
  On pourrait faire "wheel n -star -1".
*/
{
  int n=Q->param[0];
  switch(Q->code){

  case QUERY_INIT:
    if(n<3) RET_n(0);
    RET_n(2*n+1);

  case QUERY_ADJ:
    if(Q->j-Q->i==n) RET_a(1); // branche
    if(Q->j>n) RET_a(0);
    if(Q->i==0) RET_a(1); // roue à n rayons
    RET_a((Q->j-Q->i==1)||((Q->j==n)&&(Q->i==1)));
  }

  return 1;
}


int haar(query* const Q)
/*
  Utilise i<j.
  Utilise un paramètre auxiliaire Q->param[1].
*/
{
  unsigned const n=Q->param[0];
  int const k=Q->param[1];
  switch(Q->code){

  case QUERY_INIT:
    Q->param[1]=lg(n); // paramètre auxiliaire
    RET_n(2*Q->param[1]); // n=0 si k=0

  case QUERY_ADJ:
    if((Q->i>=k)||(Q->j<k)) RET_a(0); // 0 si i,j dans la même part
    int const j=(Q->i-(Q->j-k)+k)%k; // u_i adjacent à v_{i+j mod k} ?
    RET_a((n>>j)&1); // vrai ssi bit-j de n est à 1 ?
  }

  return 1;
}


int turan(query* const Q)
/*
  Utilise i<j.
*/
{
  int const n=Q->param[0];
  int const r=Q->param[1];
  switch(Q->code){

  case QUERY_INIT:
    if((n<0)||(r<=0)||(n<r)) RET_error(6); /* il faut n>=r>0 */
    RET_n(n);

  case QUERY_ADJ:
    RET_a((Q->j-Q->i)%r);
  }

  return 1;
}


int kneser(query* const Q)
/*
  Q->rep[i][0..k[ sont les ensembles représentant les sommets.
*/
{
  int v,x,y;
  int const n=Q->param[0];
  int const k=Q->param[1];
  int const r=Q->param[2];

  switch(Q->code){

  case QUERY_END:
    return free_rep(Q);

  case QUERY_NAME:
    name_vector(Q->name,Q->rep[Q->i],k,",","{}",1,"%i");
    return 0;

  case QUERY_INIT:
    if((n<0)||(k<0)||(k>n)) RET_n(0);
    SET_n(Binom(n,k)); /* on a besoin de Q->n pour allouer Q->rep */
    ALLOC2(Q->rep,Q->n,k); /* on connaît Q->n */
    if(Q->n==1) return 0; /* si Q->n=1, fin: graphe à 1 sommet */
    NALLOC(int,S,k);
    NextSet(S,-1,k); /* premier sous-ensemble */
    for(x=0;x<Q->n;x++){ /* pour tous les sommets x du graphe */
      for(y=0;y<k;y++) Q->rep[x][y]=S[y]; /* copie dans Q->rep[x] */
      NextSet(S,n,k); /* sous-ensemble suivant */
    }
    free(S);
    return 0;

  case QUERY_ADJ:
    /*
      Calcule si l'intersection possède au plus r éléments.
      L'algorithme ici est en O(k) en utilisant le fait que les
      éléments de Q->rep sont rangés dans l'ordre croissant.
    */
    v=x=y=0; /* indices pour i et j, v=nb d'élements commun */

    while((x<k)&&(y<k)&&(v<=r))
      if(Q->rep[Q->i][x]==Q->rep[Q->j][y]) v++,x++,y++;
      else if(Q->rep[Q->i][x]<Q->rep[Q->j][y]) x++; else y++;

    RET_a((v<=r));
  }

  return 1;
}


int rig(query* const Q)
/*
  Q->rep[i][0] = taille t_i de l'ensemble associé au sommet i
  Q->rep[i][1...t_i] = ensemble associé au sommet i
*/
{
  int x,y,k,t;
  switch(Q->code){

  case QUERY_END:
    FREE2(Q->rep,Q->n); // car pas alloué avec ALLOC2()
    return 0;

  case QUERY_NAME:
    name_vector(Q->name,Q->rep[Q->i]+1,Q->rep[Q->i][0],",","{}",1,"%i");
    return 0;

  case QUERY_INIT:
    SET_n(Q->param[0]);
    double const p=Q->dparam[0];
    k=Q->param[1];
    NALLOC(int,S,k+1); /* ensemble S[1...k] temporaire pour un sommet */
    ALLOC(Q->rep,Q->n);
    for(x=0;x<Q->n;x++){ /* pour chaque sommet x */
      t=0; for(y=1;y<=k;y++) if(RAND01<p) S[++t]=y; /* t=taille de S */
      ALLOC(Q->rep[x],t+1); /* espace pour le sommet x */
      Q->rep[x][0]=t; /* écrit S dans Q->rep[x][1...t] */
      for(y=1;y<=t;y++) Q->rep[x][y]=S[y];
    }
    free(S);
    return 0;

  case QUERY_ADJ:
    /*
      Détermine si l'intersection de Q->rep[i][1...] et
      Q->rep[j][1...]  est vide ou pas.  L'algorithme utilise le fait
      que les éléments de Q->rep sont rangés dans un ordre croissant.
    */

    x=y=1; /* indices pour les ensemble de i et j */
    k=Q->rep[Q->i][0]; /* taille de l'ensemble de i */
    t=Q->rep[Q->i][0]; /* taille de l'ensemble de j */

    while((x<=k)&&(y<=t)){
      if(Q->rep[Q->i][x]==Q->rep[Q->j][y]) RET_a(1);
      if(Q->rep[Q->i][x]<Q->rep[Q->j][y]) x++; else y++;
    }
    RET_a(0);
  }

  return 1;
}


/*
  Arbres des appels de fonctions récursives.

  On considère une fonction récursive sur les entiers, disons
  f(p_1,...,p_k), définies à partir de k paramètres entiers
  p_1,...,p_k et d'un certain nombre de branchements. Par exemple,
  f(n) = f(n-1) + f(n-2), elle comprend k=1 paramètre, n, et deux
  branchements, f(n-1) et f(n-2).

  La fonction d'adjacence de la forme tree_xxx(Q) est en charge de
  calculer l'arbre des appels et produit le résultat dans
  Q->rep[u][0..k+1]. Plus précisément, pour un appel u =
  (p_1,...,p_k):

  Q->rep[u][0]   = parent de u dans l'arbre des appels
  Q->rep[u][1]   = -1 pour stopper adjacency_rep()
  Q->rep[u][2]   = p_1 = 1er paramètre de l'appel de u
  Q->rep[u][3]   = p_2 = 2e paramètre de l'appel de u
  Q->rep[u] :    = : : : : : : : : : : : : : : : : : :
  Q->rep[u][k+1] = p_k = k-ième paramètre de l'appel de u

  Donc l'adjacence se calcule comme celle d'un arbre avec
  adjacency_rep() et les paramètres de l'appel u peuvent être
  retrouvés dans Q->rep[u][2...k+1], par exemple pour afficher le nom
  du sommet u.

  La fonction tree_xxx(Q) fait appel à une fonction récursive de la
  forme tree_xxx_rec(Q,code,p_1,...,p_k) où les p_i sont les k
  paramètres entiers de la fonction et où code indique l'opération à
  effectuer:

  si code<0, initialisation de la fonction et renvoie code
  si code=0, renvoie le nombre de sommets
  si code=1, calcul récursif de l'arbre, modifie Q->rep et renvoie
             l'indice du sommet u correspondant à l'appel
             (p_1,...,p_k)

  Il est important d'initialiser tree_xxx_rec() avant de pouvoir
  calculer le nombre de sommets (avec code=0) et aussi avant de
  calculer l'arbre (avec code=1) afin d'initialiser (à zéro) l'indice
  global des sommets. Les codes des différentes fonctions
  tree_xxx_rec() devraient être très proches, de même pour les
  fonctions tree_xxx(). Le parcours récursif de l'arbre devrait
  ressembler à ceci (ici pour deux branchements):

  int f1=0,f2=0; // fils non définis par défaut
  for(;;){
    /////////////////////////////////
    if(cas_terminal) break;
    f1=tree_xxx_rec(Q,code,p_1,...);
    f2=tree_xxx_rec(Q,code,q_1,...);
    break;
    /////////////////////////////////
  }

  Ce même code doit être parcouru à la fois pour le calcul du nombre
  de sommets de l'arbre (code=0) et le calcul de l'arbre lui-même
  (code=1). Notons que comme la racine est le sommet 0, il suit que
  les fils, s'il y en a, sont d'indices > 0.
*/


int tree_fibo_rec(query* const Q,int const code,int n)
// f(n) = n si n<2,
//        f(n-1)+f(n-2) sinon
{
  static int index; // compteur de sommet, indice libre
  if(code<0){ index=0; return code; } // initialisation du compteur
  int root=index++; // indice de la racine, puis 1 sommet de plus
  int f1=0,f2=0;    // 1er et 2e fils non définis par défaut

  for(;;){
    /////// parcours récursif de l'arbre //////////////////
    if(n<2) break; // cas terminal
    f1=tree_fibo_rec(Q,code,n-1); // 1er fils
    f2=tree_fibo_rec(Q,code,n-2); // 2e fils
    break;
  }////////////////////////////////////////////////////////

  if(code==0) return index; // renvoie le nombre de sommets
  // ici code=1

  // mise à jour de l'arbre
  Q->rep[root][0]=-1; // par défaut, pas de père
  Q->rep[root][1]=-1; // pour stopper adjacency_rep()
  Q->rep[root][2]=n;  // stocke le paramètre de la racine

  // mise à jour des fils, s'ils existent
  if(f1) Q->rep[f1][0]=root; // met à jour le parent du 1er fils
  if(f2) Q->rep[f2][0]=root; // met à jour le parent du 2e fils

  return root; // renvoie l'indice de la racine
}


int tree_fibo(query* const Q)
/*
  Graphe orienté.
  Utilise tree_fibo_rec().
  Utilise Q->rep[i][0..2] pour le parent et le paramètre.
*/
{
  switch(Q->code){

  case QUERY_END:
    free_graph(Q->G); Q->G=NULL;
    return free_rep(Q);

  case QUERY_ADJ:
    return adjacency_rep(Q);

  case QUERY_GRAPH:
    return graph_rep(Q);

  case QUERY_NAME:
    name_vector(Q->name,Q->rep[Q->i]+2,1,",","()",1,"%i");
    return 0;

  case QUERY_INIT:;
    int const n=Q->param[0];
    if(n<0) RET_n(0);
    Q->k=-3; // pour adjacency_rep()
    tree_fibo_rec(Q,-1,0); // initialisation
    SET_n(tree_fibo_rec(Q,0,n)); // fixe Q->n
    ALLOC2(Q->rep,Q->n,-Q->k); // table Q->rep
    tree_fibo_rec(Q,-1,0); // ré-initialisation
    tree_fibo_rec(Q,1,n);  // calcule l'arbre pour fibo(n)
    return 0;
  }

  return 1;
}


int tree_part_rec(query* const Q,int const code,int n,int k)
// si SETT.VARIANT=0:
// p(n,k) = 1 si k=1,
//          p(n-1,k-1) si n<2k
//          p(n-1,k-1)+p(n-k,k) sinon
// si SETT.VARIANT=1:
// p(n,k) = 0 si n<k,
//          1 si k=n ou k=1
//          p(n-1,k-1)+p(n-k,k) sinon
{
  static int index; // compteur de sommet, indice libre
  if(code<0){ index=0; return code; } // initialisation du compteur
  int root=index++; // indice de la racine, puis 1 sommet de plus
  int f1=0,f2=0;    // 1er et 2e fils non définis par défaut

  /////// parcours récursif de l'arbre //////////////////
  switch(SETT.VARIANT){
  case 0:
    if(k==1) break; // cas terminal
    if(n<2*k){ // cas avec 1 fils
      f1=tree_part_rec(Q,code,n-1,k-1); // 1er fils
      break;
    }
    else{ // cas avec 2 fils
      f1=tree_part_rec(Q,code,n-1,k-1); // 1er fils
      f2=tree_part_rec(Q,code,n-k,k);   // 2e fils
      break;
    }
  case 1:
    if((n<k)||(k==n)||(k==1)) break;  // cas terminal
    f1=tree_part_rec(Q,code,n-1,k-1); // 1er fils
    f2=tree_part_rec(Q,code,n-k,k);   // 2e fils
    break;
  }
  ///////////////////////////////////////////////////////

  if(code==0) return index; // renvoie le nombre de sommets
  // ici code=1

  // mise à jour de l'arbre
  Q->rep[root][0]=-1; // par défaut, pas de père
  Q->rep[root][1]=-1; // pour stopper adjacency_rep()
  Q->rep[root][2]=n;  // stocke le 1er paramètre de la racine
  Q->rep[root][3]=k;  // stocke le 2e paramètre de la racine

  // mise à jour des fils, s'ils existent
  if(f1) Q->rep[f1][0]=root; // met à jour le parent du 1er fils
  if(f2) Q->rep[f2][0]=root; // met à jour le parent du 2e fils

  return root; // renvoie l'indice de la racine
}


int tree_part(query* const Q)
/*
  Graphe orienté.
  Utilise tree_part_rec().
  Utilise Q->rep[i][0..3] pour le parent et les deux paramètres.
*/
{
  switch(Q->code){

  case QUERY_END:
    free_graph(Q->G); Q->G=NULL;
    return free_rep(Q);

  case QUERY_ADJ:
    return adjacency_rep(Q);

  case QUERY_GRAPH:
    return graph_rep(Q);

  case QUERY_NAME:
    name_vector(Q->name,Q->rep[Q->i]+2,2,",","()",1,"%i");
    return 0;

  case QUERY_INIT:
    if(SETT.VARIANT<0||SETT.VARIANT>1) Erreur(50);
    int const n=Q->param[0];
    int const k=Q->param[1];
    if(n<=0||k<=0||k>n) RET_n(0);
    Q->k=-4; // pour adjacency_rep()
    tree_part_rec(Q,-1,0,0); // initialisation
    SET_n(tree_part_rec(Q,0,n,k)); // fixe Q->n
    ALLOC2(Q->rep,Q->n,-Q->k); // table Q->rep
    tree_part_rec(Q,-1,0,0); // ré-initialisation
    tree_part_rec(Q,1,n,k);  // calcule l'arbre pour p(n,k)
    return 0;
  }

  return 1;
}


int tree_binom_rec(query* const Q,int const code,int n,int k)
// binom(n,k) = 1 si k=0 ou k=n
//              binom(n-1,k-1) + binom(n-1,k) sinon
{
  static int index; // compteur de sommet, indice libre
  if(code<0){ index=0; return code; } // initialisation du compteur
  int root=index++; // indice de la racine, puis 1 sommet de plus
  int f1=0,f2=0;    // 1er et 2e fils non définis par défaut

  for(;;){
    /////// parcours récursif de l'arbre //////////////////
    if(k==0||k==n) break; // cas terminal
    f1=tree_binom_rec(Q,code,n-1,k-1); // 1er fils
    f2=tree_binom_rec(Q,code,n-1,k);   // 2e fils
    break;
  }////////////////////////////////////////////////////////

  if(code==0) return index; // renvoie le nombre de sommets
  // ici code=1

  // mise à jour de l'arbre
  Q->rep[root][0]=-1; // par défaut, pas de père
  Q->rep[root][1]=-1; // pour stopper adjacency_rep()
  Q->rep[root][2]=n;  // stocke le paramètre de la racine
  Q->rep[root][3]=k;  // stocke le paramètre de la racine

  // mise à jour des fils, s'ils existent
  if(f1) Q->rep[f1][0]=root; // met à jour le parent du 1er fils
  if(f2) Q->rep[f2][0]=root; // met à jour le parent du 2e fils

  return root; // renvoie l'indice de la racine
}


int tree_binom(query* const Q)
/*
  Graphe orienté.
  Utilise tree_binom_rec().
  Utilise Q->rep[i][0..3] pour le parent et les 2 paramètres.
*/
{
  switch(Q->code){

  case QUERY_END:
    free_graph(Q->G); Q->G=NULL;
    return free_rep(Q);

  case QUERY_ADJ:
    return adjacency_rep(Q);

  case QUERY_GRAPH:
    return graph_rep(Q);

  case QUERY_NAME:
    name_vector(Q->name,Q->rep[Q->i]+2,2,",","()",1,"%i");
    return 0;

  case QUERY_INIT:
    if(SETT.VARIANT<0||SETT.VARIANT>1) Erreur(50);
    int const n=Q->param[0];
    int const k=Q->param[1];
    if(n<1||k<0||k>n) RET_n(0);
    Q->k=-4; // pour adjacency_rep()
    tree_binom_rec(Q,-1,0,0); // initialisation
    SET_n(tree_binom_rec(Q,0,n,k)); // fixe Q->n
    ALLOC2(Q->rep,Q->n,-Q->k); // table Q->rep
    tree_binom_rec(Q,-1,0,0); // ré-initialisation
    tree_binom_rec(Q,1,n,k);  // calcule l'arbre pour p(n,k)
    return 0;
  }

  return 1;
}


int bdrg(query* const Q)
/*
  Utilise load().

  param[]={2t,n_1,d_1, ... n_t,d_t}, donc param[0]=|param|-1.  Crée
  dans Q->G un graphe dont la distribution des degrés est donnés par
  (n_i,d_i). La construction est basée sur un matching aléatoire des
  demi-arêtes. Pour cela on construit un tableau T où chaque sommet u
  est répété deg(u) fois dans T (cela forme les demi-arêtes sortantes
  de u). Les arêtes du graphe sont alors les arêtes simples entre les
  sommets T[2*i] et T[2*i+1] (on supprime boucle et arête-multiple).
  La taille de T est égale à ∑d_i. Si elle n'est pas paire, on
  supprime une demi-arête à un sommet ayant un d_i>0. C'est toujours
  correct, car si d_i=0 pour tous les i, c'est que ∑d_i est paire.

  Considérons l'exemple suivant:

    - 1 sommet  de degré 1 (le sommet 0)
    - 2 sommets de degré 2 (les sommets 1 et 2)
    - 1 sommets de degré 3 (le sommet 3)

    => param[]={6,1,1,2,2,1,3}
    => T[]=[ 0 1 1 2 2 3 3 3 ] (on répète le sommet u deg(u) fois)
    => permute(T) = [ 2 3 2 0 3 1 3 3 ]
    => arêtes:        2-3,2-0,3-1,3-3
    => arêtes simples: 2-3, 2-0, 3-1
*/
{
  switch(Q->code){

  case QUERY_END:
  case QUERY_ADJ:
  case QUERY_GRAPH:
    return load(Q);

  case QUERY_INIT:;
    int c,u,u0,v,k,p;
    c=Q->param[0]; /* c=2*t=nombre de valeurs dans param[] sans le premier */
    if(c&1) RET_n(0); /* il faut un nombre paires de valeurs */
    for(Q->n=0,k=1;k<=c;k+=2) Q->n+=Q->param[k]; /* Q->n=nombre de sommets */
    TEST_n; // fin si graphe vide
    Q->G=new_graph(Q->n); /* crée le graphe (non vide) */
    for(k=u=0;k<c;k+=2){ /* alloue les listes */
      if(Q->param[k+2]>0) u0=u; /* mémorise un sommet avec un degré d_i>0 */
      for(p=0;p<Q->param[k+1];p++,u++){
        Q->G->d[u]=Q->param[k+2]; /* degré du sommet u */
        ALLOC(Q->G->L[u],Q->G->d[u]); /* liste d'adjacence de u */
      }
    }
    for(v=k=0;k<c;k+=2) v+=Q->param[k+1]*Q->param[k+2]; /* v=∑ d_i*n_i=2*|E| */
    if(v&1){ /* si la somme est impaire, on enlève une demi-arête au sommet u0 */
      Q->G->d[u0]--; /* u0 est nécessairement défini si la somme était impaire */
      REALLOC(Q->G->L[u0],Q->G->d[u0]); /* raccourcie la liste de u0 */
      v--; /* une demi-arête de moins */
    }
    c=v; /* c=nombre de demi-arêtes */
    NALLOC(int,T,c); /* T=tableau des demi-arêtes */
    for(u=k=0;u<Q->n;u++) /* parcourt tous les arcs et remplit T */
      for(p=0;p<Q->G->d[u];p++) T[k++]=u;
    Permute(T,c); /* mélange aléatoire les demi-arêtes */
    degres_zero(Q->G); /* pour ADD_EDGE */
    for(p=0;p<c;){ /* parcourt T et ajoute les arêtes simples */
      u=T[p++]; v=T[p++]; if(u==v) continue; /* pas de boucle */
      if(Q->G->d[u]>Q->G->d[v]) SWAP(u,v); /* pour une recherche plus rapide */
      if(SetSearch(v,Q->G->L[u],Q->G->d[u],0)<0) /* v dans Q->G->L[u] ? */
        ADD_EDGE(Q->G,u,v); /* non: ajoute u-v et met à jour la taille des listes */
    }
    free(T);
    GraphRealloc(Q->G,Q->G->d);
    return 0;
  }

  return 1;
}

// Deux routines qui servent plusieurs fois dans fdrg().

// Échange dans list[] les mini-sommets u1 et u2 tout en mettant à
// jour pos[].
#define SWAP_MINI_SOMMET(u1,u2)         \
  SWAP2(list[pos[u1]],list[pos[u2]]);   \
  SWAP(pos[u1],pos[u2]);

#define SWAP2(x,y) do{ int z=(x);(x)=(y);(y)=z;}while(0)

// Vérifie si les l'arêtes entre les sommets vi et vj formeraient une
// boucle ou une multi-arête. Si c'est le cas, on met t=1, sinon t=0.
// Pour savoir si vi et vj sont déjà voisins on cherche s'il existe un
// mini-sommet de vi qui a été pris (d'indice >= e) et qui a pour
// parent vj. Pour avoir un temps de recherche en
// O(min{deg(vi),deg(vj)}), cherche aussi dans les voisins de vj si
// deg[vj]<deg[vi].  NB: k^1 représente l'indice suivant k si k est
// pair, et précédant si k est impair.
#define NOT_GOOD_PAIR(vi,vj,t)                          \
  if(vi==vj) t=1;                                       \
  else{                                                 \
    if(deg[vj]<deg[vi]) u=vj,v=vi; else u=vi,v=vj;      \
    int d=deg[u],f=first[u],k;                          \
    for(t=0;t<d;t++){                                         \
      k=pos[f+t];                                       \
      if((k>=e)&&(parent[list[k^1]]==v)) t=d;           \
    }                                                   \
    t=(t>d);                                            \
  }


int fdrg(query* const Q)
/*
  Utilise load().

  param[] = {2t, n_1,d_1,..,n_t,d_t}.  Crée dans Q->G un graphe dont
  la distribution des degrés est donnés par param[]. La construction
  est basée sur l'algorithme (avec rejet) de [BKS10] (section 6.1)
  basé sur l'implémentation de [SW97]. Une pré-version a été
  programmée par Aliénor Brabant, en stage de L2 en juin 2016.

  L'algorithme est le suivant (ici deg(i)=degré du sommet i souhaité,
  D[i]=degré restant du sommet i, M=sum_i deg(i)=2 fois le nombre
  total d'arêtes souhaitées):

  (1) E={}, D[i]=deg(i) pour i=0..n-1, V={0,...,n-1}

  (2) Choisir i,j de V avec proba p_ij = D[i]*D[j] *
      (1-deg(i)*deg(j)/2M) parmi toutes paires avec (i,j) tq i<>j et
      {i,j} pas dans E. Ajouter {i,j} à E puis décrémenter D[i] et
      D[j].

  (3) Répéter (2) jusqu'à ce qu'on ne puisse plus rajouter d'arête à E

  (4) Si |E|<M/2, recommencer sinon G=(V,E).

  L'algorithme termine à l'étape (4) la première fois avec probabilité
  1-o(1). Pour les graphes réguliers, on peut prendre plus simplement
  p_ij = D[i]*D[j]. Pour générer un biparti aléatoire (de séquence
  fixée) on peut remplacer (2) par p_ij = D[i]*D[j] *
  (1-deg(i)*deg(j)/M) et ajouter seulement les arêtes qui ne sont pas
  dans une même part.

  On implémente l'algorithme en gérant une liste de "mini-sommets",
  qui sont les brins incidents aux sommets et qu'on doit connectés.
  Chaque sommet i possède deg(i) mini-sommets. On choisit donc deux
  mini-sommets avec la bonne probabilité p_ij tels que si connectés,
  ils ne forment ni de boucles ni de multi-arêtes. Si c'est le cas, on
  sélectionne cette paire, pour former une nouvelle arête, et l'on
  déplace ces deux mini-sommets dans la 2e partie de la liste. À la
  fin, la liste représente toutes les paires de mini-sommets
  connectés, et donc la liste des arêtes.

  Pour obtenir une complexité en O(M*dmax+dmax^4) il faut découper
  l'étape (2) en 3 phases. Il faut aussi faire attention à l'étape
  (3).  Certes, on ne peut ajouter que O(M) arêtes, mais détecter si
  l'on peut ou non ajouter encore une arête n'est pas évident. En
  effet, il peut rester des paires de mini-sommets non connectés sans
  pourtant pouvoir ajouter une seule arêtes si toutes les paires de
  mini-sommets ont des sommets déjà connectés. Voici un exemple de
  blocage pour n=5 sommets et une séquence de degré 2,2,2,3,3.

                         sommets={0,1,...,4}
                    mini-sommets={a,b,...,l}

     0  1  2  3   4                            0  1  2  3   4
    /│ /│ /│ /│\ /│\                          /│ /│ /│ /│\ /│\
    ab cd ef ghi jkl                          ab cd ef ghi jkl
    ││ ││ ││ ││* ││*                          ││ ││ ││ │││ │││
    │└─┘│ ││ │└──┘│                           │└─┘└─┼┼─┘│└─┘││
    └───┼─┘│ │    │                           └─────┼┼──┘   ││
        └──┼─┘    │                                 └┼──────┼┘
           └──────┘                                  └──────┘

  choix: ae,bc,dg,fk,hj                    choix: ah,bc,dg,el,fk,ij
  dernier choix impossible

  Cependant, pour être bloqué il doit exister dans le graphe courant
  une clique de k sommets ayant chacun encore au moins un mini-sommet
  libre. Une clique de k sommets ayant encore un mini-sommet de libre
  implique k <= dmax: un sommet i de la clique doit être connecté à
  k-1 autre sommet et ce degré est <= dmax-1 puisque un mini-sommet
  est encore libre. Autrement dit, si le nombre d'arêtes restantes M -
  ∑ D[i] = M-e > dmax^2 on ne peut être bloqué puisqu'il reste plus de
  dmax sommets avec au plus dmax-1 mini-sommets de libres.

*/
{
  switch(Q->code){

  case QUERY_END:
  case QUERY_ADJ:
  case QUERY_GRAPH:
    return load(Q);

  case QUERY_INIT:;
    int c=Q->param[0]; // c=2*t=nombre de valeurs dans param[] sans le premier
    if((c&1)||(c<0)) RET_error(6); // il faut un nombre paires de valeurs
    Q->n=graphical(Q->param+1,c/2); // Q->n=nombre de sommets
    if(Q->n<0) RET_error(34); // erreur: séquence non graphique
    TEST_n; // fin si graphe vide (si n=0)
    int u,v,i,j,k,t,d,vi,vj,ui,uj,e,p,nv,nh;

    /* calcule le nombre M de mini-sommets, pour les ALLOC() suivants */
    for(t=0,i=1;i<=c;i+=2) t+=Q->param[i]*Q->param[i+1];
    int const M=t; // M=nombre total de mini-sommets=∑d_i

    /* Conventions:
         i = indice ou position, entier de [0,M[
         u = mini-sommet, entier de [0,M[
         v = sommet, entier de [0,Q->n[
    */

    NALLOC(int,list,M); // list[i]=u, liste des mini-sommets (au départ list[i]=i)
    NALLOC(int,pos,M); // pos[u]=i, position i du mini-sommets u dans list[]
    NALLOC(int,parent,M); // parent[u]=v, sommets correspondant au mini-sommets u
    NALLOC(int,listv,Q->n); // listv[i]=v, liste des sommets libres
    NALLOC(int,dfree,Q->n); // dfree[v]=nombre de mini-sommets libre pour le sommet v
    NALLOC(int,first,Q->n); // first[v]=1er mini-sommet du sommet v;
   // les mini-sommets de v sont donc first[v], first[v]+1,..., first[v]+deg[v]-1

    /* On parcourt les (n_i,d_i) et calcule:
       - le degré max
       - la taille des listes d'adjacence du graphe final Q->G
       - le tableau first[]
       - le tableau parent[]
    */

    Q->G=new_graph(Q->n); // crée le graphe, alloue Q->G->d
    t=u=v=0; // t=degré max, u=mini-sommet, v=sommet

    for(i=1;i<=c;i+=2){
      d=Q->param[i+1]; // degré courant
      t=max(t,d); // t=max{d_i}
      for(j=0;j<Q->param[i];j++,v++){
        first[v]=u; // premier mini-sommet du sommet v
        for(k=0;k<d;k++) parent[u++]=v; // tous le même parent v
        Q->G->d[v]=d; // degré du sommet v
        ALLOC(Q->G->L[v],d); // liste d'adjacence de u
      }
    }

    int const M2=2*M; // constante pour les probas
    int const dmax=t; // dmax=degré max du graphe final
    int const ddmax=t*t; // constante dmax^2
    int const pair=(~1); // mask permettant (avec &) de rendre pair un entier
    int const noreg=(c>2); // noreg=vrai ssi le graphe n'est pas régulier
    int * const deg=Q->G->d; // raccourci: deg[v]=degré de v dans le graphe final
    NALLOC(int,listh,4*ddmax); // listh[]=liste d'arêtes possible pour la PHASE 3

    for(;;){ // forever ... sauf si la PHASE 3 réussit. En principe
             // elle réussit dès le 1er coup avec proba 1-o(1)

      e=M; // e=nombre de mini-sommets encore disponibles

      // PHASE 1
      //
      // On titre uniformément deux mini-sommets pris dans list[0..e[,
      // e étant le nombre de mini-sommets disponibles (non
      // connectés). La probabilité d'obtenir la paire de sommets
      // (vi,vj) est ainsi proportionnelle à D[vi]*D[vj]. On garde
      // cette paire avec proba 1-deg(vi)*deg(vj)/2M (ou proba 1 si
      // c'est un graphe régulier). Ainsi, la proba de succès (dans le
      // cas non-régulier) est proprotionnelle au produit (D[i]*D[j])
      // * (1-deg(vi)*deg(vj)/2M). On rejette si c'est une boucle ou
      // si vi et vj étaient déjà voisins, ce qui prend un temps de
      // O(dmax). Le nombre de répétitions est 2 en moyenne. La
      // complexité totale de la PHASE 1 est O(m*dmax) en moyenne.

      // initialise list[] et pos[]
      for(i=0;i<M;i++) list[i]=pos[i]=i;

      while(e>2*ddmax){ // on ne peut pas être bloqué avec ce test

        // choisit deux mini-sommets: list[i] et list[j]
        i=randomu(e), vi=parent[list[i]];
        j=randomu(e), vj=parent[list[j]];
        if(noreg) // NB: si le graphe est régulier, on accèpte toujours vi,vj
          if(M2*RAND01>M2-deg[vi]*deg[vj]) continue; // rejet ?
        NOT_GOOD_PAIR(vi,vj,t); // vi=vj ou si vi-vj ?
        if(t) continue; // recommence si pas bon

        // on ajoute l'arête vi-vj en déplaçant les mini-sommets
        // list[i] et list[j] en position e-1 et e-2 dans list[] tout en
        // mettant à jour pos[] et e.
        ui=list[i],uj=list[j];
        k=list[--e]; SWAP_MINI_SOMMET(ui,k); // échange ui et k
        k=list[--e]; SWAP_MINI_SOMMET(uj,k); // échange uj et k

        // NB: Après le premier SWAP_MINI_SOMMET(), list[] est
        // modifiée, et donc il est possible que le mini-sommet uj ne
        // soit plus en position j dans list[] (si j=e-1 par exemple).
        // Il faut donc fixer ui=list[i] et uj=list[j] AVANT de faire
        // le premier SWAP_MINI_SOMMET().
      }

      // PHASE 2
      //
      // Cette phase est similaire à la PHASE 1, sauf qu'on considère
      // plutôt les sommets libres que les mini-sommets libres. On
      // reste dans cette phase tant que le nombre de sommets encore
      // libres (nv) est assez grand: nv > 2dmax. On choisit deux
      // sommets libres, et on répète jusqu'à en trouver deux qui ne
      // soient pas déjà voisins (2 répétitions en moyenne). On ne
      // peut pas être bloqué puisqu'on ne peut pas avoir de clique si
      // le nombre de sommets restant est > dmax. Puis on choisit
      // uniformément un mini-sommet pour chacun des sommets, et on
      // répète jusqu'à en avoir deux non connectés (O(dmax^2)
      // répétitions en moyenne). La complexité totale de la PHASE 2
      // est O(dmax^4) en moyenne.

      // initialise (1) listv[0..nv[, la liste des sommets libres,
      // c'est-à-dire ayant encore au moins un mini-sommet de libres;
      // (2) dfree[v], le nombre de mini-sommets de libres pour v si v
      // est dans listv[] (non défini sinon).
      for(v=nv=0;v<Q->n;v++){
        u=first[v]; // u=premier mini-sommet de v
        d=k=deg[v]; // d=dfree[v]=deg[v] au départ
        for(i=0;i<k;i++) if(pos[u+i]>=e) d--;
        if(d) dfree[v]=d,listv[nv++]=v; // on ajoute v à listv[] si d>0
      }

      while(nv>2*dmax){ // ne peut pas être bloqué si nv>dmax

        // choisit deux sommets de listv[] non voisins
        i=randomu(nv), vi=listv[i];
        j=randomu(nv), vj=listv[j];
        NOT_GOOD_PAIR(vi,vj,t); // vi=vj ou si vi-vj ?
        if(t) continue; // recommence si pas bon

        // met à jour dfree[], puis éventuellement listv[] et nv
        dfree[vi]--; if(dfree[vi]==0) listv[i]=listv[--nv]; // déplace en supprimant vi
        if(j==nv) j=i; // NB: dans ce cas vj a pu être déplacé en i
        dfree[vj]--; if(dfree[vj]==0) listv[j]=listv[--nv]; // déplace en supprimant vj

        // choisit un mini-sommet pour vi et pour vj et vérifie qu'ils
        // ne soient pas déjà connectés; on ne peut pas être bloqué
        // car vi et vj ne sont pas connectés et ils ont chacun un
        // mini-sommet de libre. Le nombre de répétitions est
        // O(dmax^2) en moyenne.
        do{
          ui=first[vi]+randomu(deg[vi]);
          uj=first[vj]+randomu(deg[vj]);
        }while((pos[ui]>=e)||(pos[uj]>=e));

        // on ajoute l'arête entre les mini-sommets ui et uj, et met à
        // jour list[], pos[] et e
        k=list[--e]; SWAP_MINI_SOMMET(ui,k); // échange ui et k
        k=list[--e]; SWAP_MINI_SOMMET(uj,k); // échange uj et k
      }

      // PHASE 3
      //
      // On considère le graphe H des arêtes encore possibles, donc
      // conctant les sommets de listv[]. Il possède nv <= 2dmax
      // sommets et <= nv*(nv-1)/2 < 2dmax^2 arêtes. On choisit une
      // arête aléatoire uniforme de H qu'on accepte ensuite avec une
      // probabilité D[i]*D[j]/dmax^2. Le nombre de répétitions est
      // donc O(dmax^2) en moyenne. On met à jour H et on répète
      // jusqu'à ce que H n'ait plus de sommets libres.  Pour mettre à
      // jour H, il faut supprimer l'arête i-j choisie mais aussi
      // supprimer toutes les arêtes de H où l'un des sommets i ou j
      // apparaît si jamais D[i] ou D[j] passe à 0. Si, à l'issue de
      // la PHASE 3 le nombre d'arêtes ajoutées au graphe final est <
      // M/2 (H devient vide trop tôt), il faut alors recommencer les
      // trois phases. La complexité totale de la PHASE 3 est
      // O(dmax^4) en moyenne.

      // On considère listh[0..nh[, la liste des arêtes possibles de H
      // (graphe qu'on ne construit pas en fait) où l'on stocke chaque
      // arête possible dans des cases consécutives de listh[]. La
      // taille de ce tableau doit être nv*(nv-1) < 4dmax^2. On
      // l'initialise en balayant toutes les paires possibles de
      // sommets de listv[] et en testant leur adjacence.  Aussi, on
      // va stocker dans list[0..p[ (au début donc) les arêtes
      // générées à la PHASE 3. On a la place car celles générées aux
      // phases précédantes ont été stockées dans list[e..M[ (à la fin
      // donc) et p<=e.

      for(i=nh=0;i<nv;i++)
        for(j=i+1;j<nv;j++){ // NB: i<j
          vi=listv[i],vj=listv[j]; // vi,vj=sommets encore libre
          NOT_GOOD_PAIR(vi,vj,t); // t=(vi=vj ou vi-vj)
          if(t==0) listh[nh++]=vi,listh[nh++]=vj; // ajoute vi-vj
        }

      p=0; // p=position de la prochaine entrée libre dans list[]
      while(nh>0){ // tant qu'il reste une arête dans listh[]

        // choisit une arête i-j de listh[] uniformément
        t=(randomu(nh)&pair); // position (paire) aléatoire
        vi=listh[t],vj=listh[t+1];
        if(RAND01*ddmax>dfree[vi]*dfree[vj]) continue; // rejet ?

        // ajoute l'arête vi-vj dans list[] et l'enlève de listh[]
        list[p++]=vi,list[p++]=vj;
        listh[t+1]=listh[--nh],listh[t]=listh[--nh];

        // met à jour dfree[]
        i=(--dfree[vi]==0); // i=vrai ssi il faut supprimer vi dans listh[]
        j=(--dfree[vj]==0); // j=vrai ssi il faut supprimer vj dans listh[]

        if(i||j){
          // ici il faut supprimer vi ou vj (ou les deux) dans tout
          // listh[]. On parcourt listh[] une 1ère fois et on met des
          // paires (-1,-1) si vi ou vj apparaît, puis une 2e fois
          // pour enlever les (-1,-1) en délaçant la dernière de
          // listh[]. NB: si v est en position t dans listh[], alors
          // son voisin est en position t^1. Cela prend un temps
          // |listh|=O(dmax^2), le même temps pour accepter vi-vj en
          // moyenne.
          for(t=0;t<nh;t++)
            if((i&&(listh[t]==vi))||(j&&(listh[t]==vj)))
              listh[t]=listh[t^1]=-1; // efface l'arête contenant vi ou vj
          t=0;
          while(t<nh)
            if(listh[t]<0) listh[t+1]=listh[--nh],listh[t]=listh[--nh];
            else t+=2;
        }
      }

      if(p==e) break; // fin: list[] est complètement remplie
    }

    // on écrit les arêtes de list[] dans Q->G, le codage des arêtes
    // n'est pas le même avant et après la position e
    degres_zero(Q->G); // pour ADD_EDGE(Q->G,...)
    for(i=0;i<e;i+=2) ADD_EDGE(Q->G,list[i],list[i+1]);
    for(;i<M;i+=2) ADD_EDGE(Q->G,parent[list[i]],parent[list[i+1]]);

    free(list);
    free(pos);
    free(parent);
    free(first);
    free(listv);
    free(listh);
    free(dfree);

    return 0;
  }

  return 1;
}
#undef SWAP_MINI_SOMMET
#undef NOT_GOOD_PAIR


int seg_intersection(point p1,point q1,point p2,point q2){
/*
  Renvoie vrai ssi le segment ]p1q1[ intersecte le segment
  ]p2q2[. Pour s'intersecter il faut que: (1) les points p2,q2 soient
  de part et d'autre de la droite portée par (p1q1); et (2) les points
  p1,q1 soient de part et d'autre de la droite portée par
  [p2q2]. Sinon, si les points sont colinéaires et il faut tester si
  l'un des points appartient au segment de l'autre.

  Pour déterminer si point X est au-dessus, en-dessous ou sur la
  droite portée par (AB) il suffit de calculer le signe de
  det(X-A,B-A).
*/
  double const dp2=det(q1.x-p1.x,q1.y-p1.y,p2.x-p1.x,p2.y-p1.y); // p2 au-dessus de (p1q1) ?
  double const dq2=det(q1.x-p1.x,q1.y-p1.y,q2.x-p1.x,q2.y-p1.y); // q2 au-dessus de (p1q1) ?
  double const dp1=det(q2.x-p2.x,q2.y-p2.y,p1.x-p2.x,p1.y-p2.y); // p1 au-dessus de (p2q2) ?
  double const dq1=det(q2.x-p2.x,q2.y-p2.y,q1.x-p2.x,q1.y-p2.y); // q1 au-dessus de (p2q2) ?

  if((dp2*dq2<0)&&(dp1*dq1<0)) return 1; // cas général

// est-ce que C est dans ]AB[ ?
#define IS_IN(C,A,B)                            \
  ( (min(A.x,B.x)<C.x)&&(C.x<max(A.x,B.x))&&    \
    (min(A.y,B.y)<C.y)&&(C.y<max(A.y,B.y)) )

  if((dp2==0)&&(IS_IN(p2,p1,q1))) return 1; // p2 dans ]p1q1[
  if((dq2==0)&&(IS_IN(q2,p1,q1))) return 1; // q2 dans ]p1q1[
  if((dp1==0)&&(IS_IN(p1,p2,q2))) return 1; // p1 dans ]p2q2[
  if((dq1==0)&&(IS_IN(q1,p2,q2))) return 1; // q1 dans ]p2q2[
#undef IS_IN

  return 0;
}


int rlt(query* const Q)
/*
  Utilise load().

  Pour simplifier, on prend V = [0,2p[ x [0,2q[ comme ensemble de
  points de la grille, c'est-à-dire les couples (i,j) avec i et j
  pairs. On en déduit que l'ensemble M des points milieu est [0,2p-1[
  x [0,2q-1[ \ V, c'est-à-dire des points qui ont au moins une
  coordonnées impaires.

  Pour chaque point milieu R, il faut prendre tous les points A
  possibles de la grille et vérifier que le point B symétrique de A
  selon R est dans la grille, que l'arête résultante (le segment [AB])
  soit de la bonne longueur (<=d) et n'intersectent aucune autre arête
  déjà en place dans E.
*/
{
  switch(Q->code){

  case QUERY_ADJ:
  case QUERY_GRAPH:
    return load(Q);

  case QUERY_END:
    return free_pos(Q)||load(Q);

  case QUERY_INIT:;
    int const p=Q->param[0];
    int const q=Q->param[1];
    if((p<=0)||(q<=0)) RET_n(0);
    Q->n=p*q;

    int d=Q->param[2];
    if(d<0) d=2*Q->n; // d=+∞
    d=2*d-1; // d=1->1, d=2->3, d=3->5, etc.

    int const m=(2*p-1)*(2*q-1)-p*q; // m=nombre d'arêtes=nombre de points dans M
    int const mod2=(~1); // mask (avec &) pour entier pair inférieur

    // t=nombre de points maximum que l'on peut mettre dans L
    int t=(p&1); t=(p==1)? 1 : p*(q-t)/2+t;

    NALLOC(int,M,2*m); // M=liste de points milieu de chaque arête
    NALLOC(int,E,4*m); // E=liste des segments [AB] qui sont des arêtes
    NALLOC(int,L,2*t); // L=liste des points A possibles pour un point R de M
    Q->G=new_graph(Q->n); // NB: les degrés sont nuls

    int i,j,k,u,v;
    int Ri,Rj,i0,i1,j0,j1,di,dj;
    point A,B,E0,E1;
    int nM=0;
    int nE=0;
    int nL;

    // initialise les points de M
    if(d) // si d=0, il faut nM=0
      for(i=0;i<2*p-1;i++)
        for(j=0;j<2*q-1;j++)
          if((i&1)||(j&1)) M[nM++]=i,M[nM++]=j; // au moins une coord. impaire

    while(nM){ // tant que M n'est pas vide (et d<>0)
      t=randomu(nM)&mod2; // position (paire) aléatoire
      Ri=M[t],Rj=M[t+1]; // R=(Ri,Rj) points aléatoire de M
      M[t+1]=M[--nM],M[t]=M[--nM]; // supprime R de M

      // détermine la liste L des points A=(i,j) possibles pour R. Il
      // faut R milieu de [AB] donc B=2R-A, A et B dans [0,2p-1[ x
      // [0,2q-1[, et aussi que ]AB[ ne soit pas trop grand et ne
      // contienne aucun point entier à part R. Pour cela, il suffit
      // que les coordonnées de (R-A) soient premières entre elles. A
      // cause des symétries, seuls certains points A doivent être
      // testés dans le rectangle [i0,i1]x[j0,j1] comme suit:
      if(Rj<q) j0=0,j1=Rj&mod2; else j0=(Rj+1)&mod2,j1=2*q-2;
      if(Ri<p) i0=0,i1=2*Ri; else i0=2*Ri-2*p+2,i1=2*p-2;

      nL=0;
      for(i=i0;i<=i1;i+=2){
        A.y=i;B.y=2*Ri-i;di=abs(i-Ri);
        for(j=j0;j<=j1;j+=2){
          dj=abs(j-Rj);
          if((j==Rj)&&(i>Ri)) continue; // AR même colonne et A au-dessus
          if((j==Rj)&&(di>1)) continue; // AR même colonne et A,R pas voisins
          if((i==Ri)&&(dj>1)) continue; // AR même ligne et A,R pas voisins
          if(max(di,dj)>d) continue; // [AR] est trop long
          if(pgcd(di,dj)!=1) continue; // ]AR[ contient un point entier
          A.x=j;B.x=2*Rj-j;
          // est-ce que ]AB[ intersecte une arête de E ?
          for(k=0;k<nE;k+=4){ // pour toutes les arêtes e=(E0,E1) de E
            E0.y=E[k+0],E0.x=E[k+1];
            E1.y=E[k+2],E1.x=E[k+3];
            if(seg_intersection(A,B,E0,E1)) break; // si intersection
          }
          if(k<nE) continue; // A n'est pas bon: suivant
          L[nL++]=i,L[nL++]=j; // ajoute A=(i,j) à L
        }
      }

      // choisit un point A de L, met à jour le degré des sommets A et
      // B, et met l'arête correspondante dans E
      t=randomu(nL)&mod2; // position (paire) aléatoire
      u=(   L[t]/2)*q + (   L[t+1]/2); // u=numéro du sommet de A
      v=(Ri-L[t]/2)*q + (Rj-L[t+1]/2); // v=numéro du sommet de B
      Q->G->d[u]++;
      Q->G->d[v]++;
      E[nE++]=L[t],E[nE++]=L[t+1]; // A
      E[nE++]=2*Ri-L[t],E[nE++]=2*Rj-L[t+1]; // B
    }

    // copie les arêtes de E dans Q->G
    for(u=0;u<Q->G->n;u++) ALLOC(Q->G->L[u],Q->G->d[u]); // alloue les listes
    degres_zero(Q->G); // pour ADD_EDGE()
    for(k=0;k<nE;k+=4){
      u=(E[k+0]/2)*q + (E[k+1]/2); // u=numéro du sommet de A
      v=(E[k+2]/2)*q + (E[k+3]/2); // v=numéro du sommet de B
      ADD_EDGE(Q->G,u,v); // ajoute l'arête u-v
    }

    // fin
    free(M);
    free(E);
    free(L);
    return 0;
  }

  return 1;
}


int mikado(query* const Q)
/*
  À FINIR.

  mikado n: graphe planaire aléatoire généré par le processus
  suivant. On tire au hasard n segments de lignes dans le plan. Les
  sommets sont les intersections et les extrémités des segments, et
  les arêtes sont les sous-segments lorsque les sommets sont supprimés
  (c'est-à-dire les sous-segments en deux sommets consécutifs d'un
  même segment). Tout graphe planaire sans sommet isolé peut être
  généré par ce procéder, chaque segment étant précisément une
  arête. C'est un graphe géométrique. Pour le dessiner, il suffit de
  dessiner les segments, puis d'ajouter les intersections. On pourrait
  avoir la variante, mikado -n, où tous les extrémités des segments
  (les sommets de degré 1) ont été supprimés. Le nombre maximum de
  sommets est (n+1)*(n+2)/2-1 et n*(n-1)*25/216 + 2n en moyenne (pour
  un tirage uniforme dans [0,1]^2). Dans le tirage, il ne peut avoir
  deux segments colinéaires s'intersectant.

  Comme une ligne coupe au plus toutes les autres, le nombre de
  sommets maximum vérifie Nmax(n) = Nmax(n-1) + (n+1) avec Nmax(1)=2
  car un segment a deux extrémités qui sont des sommets. Cela fait
  Nmax(n) = 2 + 3 + ... + n + (n+1) = (n+1)*(n+2)/2-1. En moyenne le
  nombre de sommets est binom(n,2)*1/3*p(4) = n(n-1)*25/216 où
  p(4)=(5/6)^2 est la probabilité d'avoir 4 points en position
  convexe. En effet, étant donnés 4 points A,B,C,D en position
  convexe, exactement une paire de segments sur ces 4 points peut
  s'intersecter parmi les 3 cas suivants: soit AB intersecte CD, soit
  AC intersecte BD, soit AD intersecte BC. En position non-convexe
  aucune intersection n'est possible. En passant, la probabilité
  d'avoir n points du carré en position convexe vaut p(n) =
  (binom{2(n-1)}{n-1}/n!)^2 [Valtr95].
*/
{
  int const n=Q->param[0];

  switch(Q->code){

  case QUERY_END:
    return free_pos(Q);

  case QUERY_INIT:;
    int v,i,j,i2,j2;
    int const p=2*n; // p=nombre de points, n=nombre de segments
    // tirage de 2n points qui doit être valide: il ne faut pas deux
    // segments colinéaires s'intersectant.
    SET_n(p);
    do{
      InitXY(Q);
      /*
        Pour tester qu'il n'y a pas deux segments colinéaires et
        intersectant, disons [A,B] et [C,D] où A,B,C,D sont des points
        du plan, il faut faire:

        - tester si C ou D est dans [A,B] ou bien A ou B est dans [C,D] (sinon pas de problème)
        - tester si det(B-A,C-A)=0 (sinon pas de problème)
        - tester si det(C-A,D-A)=0 (sinon pas de problème)
      */
      for(i=1,i2=2;i<n;i++,i2+=2){ // pour chaque paires (i,j) de segments
        point const A={Q->xpos[i2],Q->ypos[i2]};
        point const B={Q->xpos[i2+1],Q->ypos[i2+1]};
        for(j=j2=0;j<i;j++,j2+=2){
          point const C={Q->xpos[j2],Q->ypos[j2]};
          point const D={Q->xpos[j2+1],Q->ypos[j2+1]};
          // voir seg_intersection();
          v=seg_intersection(A,B,C,D);
        }
      }
    }while(v);
    SET_n(n);
    int const m=(n+1)*(n+2)/2; // nombre maximum de points
    REALLOC(Q->xpos,m);
    REALLOC(Q->ypos,m);
    return 1;

  case QUERY_ADJ:
    RET_a(1);
  }

  return 1;
}


int kout(query* const Q)
/*
  Modifie Q->i et Q->j.
  Marche aussi en orienté.

  Q->rep[i]=tableau des voisins de i. Si Q->rep[i][j]<0, alors c'est
  la fin prématurée de la liste, par défaut on ne lit qu'au plus les k
  premières cases. Attention ! Si i<j, alors Q->rep[i] ne peut pas
  contenir le sommet j (qui a été crée après i).
*/
{
  switch(Q->code){

  case QUERY_END:
    free_graph(Q->G); Q->G=NULL;
    return free_rep(Q);

  case QUERY_ADJ:
    return adjacency_rep(Q);

  case QUERY_GRAPH:
    return graph_rep(Q);

  case QUERY_INIT:;
    int const n=Q->param[0];
    int const k=Q->param[1];
    if((k<1)||(k>=n)) Erreur(6); // paramètre incorrect
    SET_n(n);
    Q->k=-k; // pour adjacency_rep()
    ALLOC2(Q->rep,n,k);
    NALLOC(int,T,n);
    int r,d,z,x,y;

    Q->rep[0][0]=-1;  // le sommet 0 est seul !
    for(x=1;x<n;x++){ // x=prochain sommet à rajouter
      r=min(x,k);     // le degré de x sera au plus r=min{x,k}>0
      d=1+randomu(r); // choisir un degré d pour x: d∈[1,...,r]
      for(y=0;y<x;y++) T[y]=y; // tableau des voisins possibles
      r=x;              // r-1=index du dernier élément de T
      for(y=0;y<d;y++){ // choisir d voisins dans T
        z=randomu(r);   // on choisit un voisin parmi ceux qui restent
        Q->rep[x][y]=T[z]; // le y-ème voisin de x est T[z]
        T[z]=T[--r];       // supprime T[z] et met le dernier élément de T à sa place
      }
      if(d<k) Q->rep[x][d]=-1; // arrête la liste des voisins de x
    }

    free(T);
    return 0;

  }

  return 1;
}


int expander(query* const Q)
/*
  Q->rep[i]=tableau des k>0 successeurs de i. Il est possible que le même
  voisin apparaisse plusieurs fois dans Q->rep[i].

  Algorithme:
   1. on part du tableau T[i]=i, pour i=0..n-1
   2. on forme le cycle T[0]-T[1]-...-T[n-1]-T[0]
   3. on permute seulement les n-1 premières valeurs de T
   4. on recommence en 2.

  Il faut répéter k fois la ligne 2, cependant on a pas besoin
  d'effectuer la dernière permutation de la ligne 3. Rem: il est
  inutile de permuter les n cases de T, seule les n-1 première cases
  suffisent car il s'agit de permutations circulaires.
*/
{
  switch(Q->code){

  case QUERY_END:
    free_graph(Q->G); Q->G=NULL;
    return free_rep(Q);

  case QUERY_ADJ:
    return adjacency_rep(Q);

  case QUERY_GRAPH:
    return graph_rep(Q);

  case QUERY_INIT:
    SET_n(Q->param[0]);
    int k=Q->param[1]; if(k<1) RET_n(0); /* k>0 */
    Q->k=k; // pour adjacency_rep()
    ALLOC2(Q->rep,Q->n,k);
    NALLOCZ(int,T,Q->n,_i); /* tableau pour une permutation aléatoire */

    int c,t;
    for(c=0;c<k;){ /* répète k fois, pour chaque cycle */
      for(t=0;t<Q->n;t++) Q->rep[T[t]][c]=T[(t+1)%Q->n]; /* suit et copie le cycle c */
      if(++c<k) Permute(T,Q->n-1); /* permutation aléatoire (inutile le dernier coup) */
      /* seul Q->n-1 éléments ont besoin d'être permutés (permutation circulaire) */
    }

    free(T);
    return 0;
  }

  return 1;
}


int margulis(query* const Q)
{
  int const n=Q->param[0];
  switch(Q->code){

  case QUERY_NAME:
    name_base(Q->name,Q->i,Q->param[0],2,",","()",1);
    return 0;

  case QUERY_INIT:;
    if(n<1) RET_n(0); /* n>0 */
    SET_n(n*n);
    return 0;

  case QUERY_ADJ:;
    int const x=Q->i%n;
    int const y=Q->i/n;
    int const u=Q->j%n;
    int const v=Q->j/n;
    if((u==(x+y)%n)  &&(v==y)) RET_a(1);
    if((u==(x-y+n)%n)&&(v==y)) RET_a(1);
    if((u==x)&&(v==(y+x)%n))   RET_a(1);
    if((u==x)&&(v==(y-x+n)%n)) RET_a(1);
    if((u==(x+y+1)%n)  &&(v==y)) RET_a(1);
    if((u==(x-y+1+n)%n)&&(v==y)) RET_a(1);
    if((u==x)&&(v==(y+x+1)%n))   RET_a(1);
    if((u==x)&&(v==(y-x+1+n)%n)) RET_a(1);
    RET_a(0);
  }

  return 1;
}


#include "graph_from_array.c"


/***********************************

        FONCTIONS DU PROGRAMME
              PRINCIPAL

***********************************/

int InitVertex(int const n,double const p)
/*
  Remplit le tableau GRAPH.V[i] donnant l'étiquette finale du sommet i et
  supprime certains des n sommets suivant la valeur p. Si p<0, alors
  on supprime exactement |p| sommets. Utilise aussi SETT.SHIFT.  Si SETT.PERMUTE
  est vrai GRAPH.V[] est remplit d'une permutation aléatoire de
  SETT.SHIFT+[0,n[. Si GRAPH.V[i]=-1 cela signifie que i a été supprimé (p).  La
  fonction retourne le nombre de sommets final du graphe, c'est-à-dire
  le nombre d'étiquettes >=0. Si k sommets ont été supprimés, alors
  les valeurs de GRAPH.V[] sont dans SETT.SHIFT+[0,n-k[.

  Initialise aussi le tableau GRAPH.VF[j], avec j=0...n-k, de sorte que
  GRAPH.VF[j]=i si GRAPH.VF[i] est le j-ème sommet non supprimé. Il est important
  que GRAPH.VF[] ait une taille de Q->n au départ. Un realloc() le
  redimensionne plus tard dans la fonction.
*/
{
  int i,j,r; // r=n-(nb de sommets supprimés)

  /* supprime les sommets */

  if(p<0){ // ici on en supprime exactement |p| sommets
    for(i=0;i<n;i++) GRAPH.VF[i]=i; // on va se servir temporairement de GRAPH.VF
    r=-(int)p;  // les r premières valeurs de GRAPH.VF seront les sommets à supprimer
    r=min(r,n); // r ne doit pas dépasser n
    for(i=0;i<r;i++){
      j=i+randomu(n-i); // ressemble à Permute() mais pas tout à fait !
      SWAP(GRAPH.VF[i],GRAPH.VF[j]);
    }
    for(i=0;i<r;i++) GRAPH.V[GRAPH.VF[i]]=-1; // on supprime ces r sommets
    for(i=r=0;i<n;i++) // on remplit GRAPH.V et GRAPH.VF
      if(GRAPH.V[i]>=0) { GRAPH.VF[r]=i; GRAPH.V[i]=r++; }
  }
  else{ /* ici on supprime chacun des n sommets avec proba p */
    long const seuil=(double)p*(double)RAND_MAX;
    for(i=r=0;i<n;i++)
      if(random()<=seuil) GRAPH.V[i]=-1;
      else { GRAPH.VF[r]=i; GRAPH.V[i]=r++; }
  } /* dans les deux cas r = nombre de sommets restant */

  /* réajuste le tableau GRAPH.VF à la taille minimum */

  REALLOC(GRAPH.VF,r);
  if(SETT.PERMUTE) Permute(GRAPH.V,n);

  /* ne rien faire si SETT.SHIFT=0 */

  if(SETT.SHIFT>0)
    for(i=0;i<r;i++)
      GRAPH.V[GRAPH.VF[i]] += SETT.SHIFT;

  return r;
}


void ScanINC(int* const dmax,int* const dmin,int* const m)
/*
  Calcule, en fonction des tableaux GRAPH.INC[] et GRAPH.VF[], le degré max, le
  degré min et le nombre d'arêtes du graphe final.
*/
{
  int d,i;
  *m=*dmax=0;
  *dmin=INT_MAX;
  if(GRAPH.NF<1) *dmin=0;
  for(i=0;i<GRAPH.NF;i++){
    d=GRAPH.INC[GRAPH.VF[i]]; /* d=degré du i-ème sommet existant */
    *dmax=max(*dmax,d);
    *dmin=min(*dmin,d);
    *m += d;
  }
  *m >>= 1;
  return;
}


string DateHeure(void)
/*
  Renvoie la date et l'heure courante sous forme de chaîne de
  caractères. Il ne faut pas faire de free() sur le pointeur retourné.
*/
#define DATE_FORMAT "%d/%m/%Y - %Hh%M'%S"
#define SIZE_DATE 22 // avec le 0 final
{
  static char date[SIZE_DATE];
  time_t t=time(NULL);
  struct tm *tm=localtime(&t);
  strftime(date,SIZE_DATE,DATE_FORMAT,tm);
  date[SIZE_DATE-1]=0;
  return date;
}
#undef DATE_FORMAT
#undef SIZE_DATE


void Header(int const code)
/*
  Affiche et calcule un préambule (date, nom du graphe, nombre de
  sommets). Suivant la valeur de code, le nombre d'arêtes est donnée.
  Si le bit-0 de code est à 1, alors l'en-tête de base est affichée.
  Si le bit-1 de code est à 1, alors on affiche le nombre d'arêtes, le
  degré min et max.

*/
{
  /* affichage de la date, nom du graphe, ligne de commande et de n */
  if(code&1){
    printf("//\n");
    printf("// %s - seed=%u\n",DateHeure(),SETT.SEED);
    printf("// %s\n",MakeCMD(NULL,0,ARGC)); // ne pas libérer ce pointeur
    printf("// n=%i",GRAPH.NF);
  }

  /* affichage du nombre d'arêtes, maxdeg et mindeg */
  if(code&2){
    int maxdeg,mindeg,nbedges;
    ScanINC(&maxdeg,&mindeg,&nbedges);
    if(!(code&1)) printf("//\n//");
    printf(" m=%i",nbedges);
    printf(" maxdeg=%i",maxdeg);
    printf(" mindeg=%i",mindeg);
  }

  if(code) printf("\n//\n");
}


static inline string ComputeName(query* const Q, int const i)
/*
  Routine servant plusieurs fois dans Out(Q) pour l'affichage à la
  volée du sommet i. On renvoie le nom du sommet à afficher dans
  Q->name. Par défaut c'est GRAPH.V[i]. Dans le cas du format standard on
  affiche le nom donné par Q->adj(Q) et QUERY_NAME, ou bien les
  coordonnées Q->xpos,Q->ypos suivant le cas (|SETT.LABEL|==3).

  NB: Dans le cas du format dot, il faut laisser les indices (donc
  GRAPH.V[i]) car les "label"s des sommets sont codés seulement à la fin
  dans l'attribut "label".

  Modifie: Q->i, Q->code, Q->name
*/
{
  sprintf(Q->name,"%i",(GRAPH.V==NULL)?i:GRAPH.V[i]); /* par défaut name="GRAPH.V[i]" */
  if(SETT.FORMAT==F_standard){
    if(abs(SETT.LABEL)==1){ Q->code=QUERY_NAME; Q->i=i; Q->adj(Q); }
    if(SETT.POS && abs(SETT.LABEL)==3) sprintf(Q->name,"(%g,%g)",Q->xpos[i],Q->ypos[i]);
  }
  return Q->name;
}


void Out(query* const Q)
/*
  Affiche l'arête i-j suivant le format SETT.FORMAT.  Attention ! Il est
  possible que Q->code soit modifié (en QUERY_NAME).

  Si SETT.HEADER=1, alors Out() doit se charger d'afficher un en-tête.

  Si SETT.CHECK>0 alors Out() doit se charger de créer et de remplir la
  liste d'adjacence du graphe SETT.GF et de déterminer son nombre de
  sommets GRAPH.NF. Pour cela une liste (type "list") est créée et
  progressivement rempli. À la fin, on calcule SETT.GF avec List2Graph().

  Variables globales éventuellement modifiées:
  - N, SETT.GF, GRAPH.NF, GRAPH.VF, NAME
  - SETT.CAPTION, COLOR.NPAL, COLOR.PALETTE
  - SETT.VERTEX0, VERTEXN
  - USERDOT, SETT.ROUND

  Autres variables globales utilisées:
  - SETT.CHECK, SETT.FORMAT, SETT.WIDTH
  - SETT.HEADER, SETT.VCOLOR
  - SETT.XMIN, SETT.XMAX, SETT.YMIN, SETT.YMAX
  - VSIZEK, VSIZESTD, VSIZEXY
  - SETT.POS, SETT.LABEL, LEN,
  - COLOR.PARAM_PAL, CPARAM
  - COLOR.COLOR_CHAR, COLOR.COLOR_RGB
*/
{
  int x,y,z;
  double w;

  /* variables qui conservent leurs valeurs d'un appel à l'autre */
  static list *L0,*L1,*L2; // pour -check: tête, dernier, avant-dernier
  static int cpt;  // compteur d'arêtes ou de sommets isolés par ligne
  static int last; // extrémité de la dernière arête affichée
  static string sep1; // séparateur d'arête: "" (pour standard) ou ";" (dot)
  static string sep2; // autre séparateur
  static string sepe; // caractère pour une arête: "-" (pour standard) ou "--" (dot)

  int const i=Q->i;
  int j=Q->j;

  switch(Q->code){


  case QUERY_INIT:
    //------------------------------------
    // initialise la fonction
    //------------------------------------

    cpt=0;
    last=-1;
    if(SETT.CHECK) L0=L1=L2=new_list(); /* initialise la liste */

    switch(SETT.FORMAT){

    case F_standard:
      if(SETT.HEADER) Header(1);
      sep1="";
      sep2=" ";
      sepe=(Q->directed)?"->":"-";
      return;

    case F_userdot:
      USERDOT.i=USERDOT.j=-1;
      USERDOT.adj=NULL;
      USERDOT.ptr=NULL;
      // puis pareil que F_dot

    case F_dot:
      if(SETT.HEADER) Header(1);
      printf("%sgraph {\n",(Q->directed)?"di":"");
      if(SETT.CAPTION){
        printf("\tgraph [label=\"%s\"];\n",SETT.CAPTION);
        free(SETT.CAPTION);
        SETT.CAPTION=NULL;
      }
      if(SETT.DOTSCALE){ // si "auto" on calule une échelle en fontion de √n ou des BB
        int b=(strcmp(SETT.DOTSCALE,"auto")==0); // =1 ssi on fait un alloc()
        cstring dotscale = SETT.DOTSCALE;
        string dotscale_buf;
        if(b){
          ALLOC(dotscale_buf,20); // alloue de la place pour écrire le facteur
          if(SETT.POS) sprintf(dotscale_buf,"%g",1.0/(1+max(SETT.XMAX-SETT.XMIN,SETT.YMAX-SETT.YMIN)));
          else sprintf(dotscale_buf,"%g",1.0/(1+(int)(sqrt(Q->n))));
          dotscale = dotscale_buf;
        }
        printf("\tgraph [scale=\"%s\"];\n",dotscale);
        if(b){ free(dotscale_buf); SETT.DOTSCALE=NULL; }
      }
      if(SETT.VCOLOR&0x10){ /* "list" */
        printf("\tgraph [layout=nop, splines=line];\n");
        printf("\tnode [height=1.0, width=0.4, style=filled, shape=rectangle];\n");
        return;
      }
      if(SETT.POS){
        w=PosAspect(Q);
        /* layout=nop: pour dire à dot de ne pas re-calculer les positions */
        printf("\tgraph [layout=nop, splines=line, bb=\"%.2lf,%.2lf,%.2lf,%.2lf\"];\n",
               w*SETT.XMIN-2*VSIZEK*VSIZEXY,w*SETT.YMIN-2*VSIZEK*VSIZEXY,
               w*SETT.XMAX+2*VSIZEK*VSIZEXY,w*SETT.YMAX+2*VSIZEK*VSIZEXY);
        /* si on ne met pas le "2*" on a des sommets tronqués ... */

        /* affiche éventuellement une sous-grille carrée, avant le
           graphe pour qu'elle apparaisse en arrière-plan. Le nombre
           de points vaut SETT.XYgrid, Q->n ou sqrt(Q->n) */
        z=Q->n; // 1er sommet disponible après ceux de G
        if(SETT.XYgrid<0) SETT.XYgrid=(SETT.XYtype==XY_PERM)? Q->n : 1+(int)(sqrt(Q->n));
        if(SETT.XYgrid>1){ // il faut au moins deux lignes et colonnes
          printf("\n\tsubgraph {\n");
          printf("\t\tnode [label=\"\", height=0, width=0, shape=point, style=invis];\n");
          printf("\t\tedge [color=gray, penwidth=0.6];");
          double const rx=(double)(SETT.XMAX-SETT.XMIN)/(SETT.XYgrid-1); // pas de la grille en X
          double const ry=(double)(SETT.YMAX-SETT.YMIN)/(SETT.XYgrid-1); // pas de la grille en Y
          for(y=0;y<SETT.XYgrid;y++){
              for(x=0;x<SETT.XYgrid;x++){
                /* affiche le sommet courant (x,y) ainsi que deux
                   arêtes incidentes vers les voisins (x+1,y) et
                   (x,y+1), s'ils existent */
                printf("\n\t\t%i [pos=\"%lf,%lf\"];",z,
                       w*(SETT.XMIN+(double)x*rx),
                       w*(SETT.YMIN+(double)y*ry));
                if(x+1<SETT.XYgrid) printf("\t%i--%i;",z,z+1); // arête vers (x+1,y)
                if(y+1<SETT.XYgrid) printf("\t%i--%i;",z,z+SETT.XYgrid); // arête vers (x,y+1)
                z++; // prochain sommet
              }
            }
          printf("\n\t}\n\n");
        }
        if(SETT.XYzero){ /* ajoute l'origine (0,0) */
          printf("%s\tsubgraph {\n",(SETT.XYgrid>1)?"":"\n");
          printf("\t\tzero [label=\"\", pos=\"0,0\", shape=circle, ");
          printf("height=0.1, width=0.1, color=red, fixedsize=true];\n");
          printf("\n\t}\n\n");
        }
        if(SETT.XYborder){ /* ajoute un bord */
          string s="rectangle";
          if((SETT.XYtype=XY_DISK)||(SETT.XYtype==XY_CIRCLE)||(SETT.XYtype==XY_HYPER)) s="circle";
          printf("%s\tsubgraph {\n",(SETT.XYgrid>1)||(SETT.XYzero)?"":"\n");
          printf("\t\tbord [label=\"\", pos=\"0,0\", shape=%s,",s);
          printf(" height=1.0, width=1.0, color=blue, fixedsize=true];\n");
          printf("\n\t}\n\n");
        }
      }
      printf("\tnode [");
      if(SETT.LABEL<=0) printf("label=\"\", shape=point, "); /* sans label centré */
      w=SETT.POS?VSIZESTD:VSIZEXY; /* taille des sommets */
      printf("height=%.2lf, width=%.2lf];\n",w,w);
      if(strcmp(SETT.DOTFILTER,"neato")==0) printf("\tedge [len=%.2lf];\n",LEN);
      if(SETT.DOTDIRTYPE) printf("\tedge [dir=%s];\n",SETT.DOTDIRTYPE);
      sep1=";";
      sep2="; ";
      sepe=(Q->directed)?"->":"--";
      if(SETT.DOTATTR) printf("\n// -dot attr\n%s\n\n",SETT.DOTATTR);
      return; // fin du case F_dot:

    case F_html:
      printf("<!DOCTYPE html>\n");
      printf("<html lang=\"fr\">\n");
      printf("<head>\n");
      printf("<meta charset=\"utf-8\" />\n");
      printf("<title>%s</title>\n\n",MakeCMD(NULL,0,ARGC));
      printf("<script>\n");
      printf("  function load_script(url){ document.write('<script src=\"'+url+'\"><\\/script>'); }\n");
      printf("  function load_style(url){\n");
      printf("    var d=document;\n");
      printf("    var c=d.createElement(\"link\");\n");
      printf("    c.rel=\"stylesheet\";\n");
      printf("    c.href=url;\n");
      printf("    d=d.head;\n");
      printf("    d.insertBefore(c,d.childNodes[d.childNodes.length-1].nextSibling);\n");
      printf("    }\n");
      printf("</script>\n\n");
      printf("<script src=\"%s\"",URL_vis_js1);
      printf(" onerror=\"load_script('%s');\"></script>\n\n",URL_vis_js2);
      printf("<link href=\"%s\" rel=\"stylesheet\" type=\"text/css\"",URL_vis_css1);
      printf(" onerror=\"load_style('%s');\" />\n\n",URL_vis_css2);
      printf("<style type=\"text/css\">\n");
      printf("  html, body { padding: 0; margin: 0; width: 100%%; height: 100%% }\n");
      printf("  #G { width: 100%%; height: 100%% }\n");
      printf("</style>\n\n");
      printf("</head>\n\n");
      printf("<body>\n");
      printf("<div id=G></div>\n");
      printf("<script>\n\n");
      printf("var E = new vis.DataSet([\n"); // pour les arêtes
      return; // fin du case F_html:

    }
    return; // termine QUERY_INIT


  case QUERY_END:
    //----------------------------------
    // termine la fonction
    //----------------------------------

    if(SETT.CHECK){ /* on crée SETT.GF en fonction de la liste L0 */
      free(L1); /* supprime la sentienelle (dernier élément) de L0 */
      if(L0==L1) SETT.GF=new_graph(0); /* si premier = dernier alors graphe vide */
      else{
        L2->next=NULL; /* coupe la liste à l'avant dernier élément qui a été supprimer */
        SETT.GF=List2Graph(L0,4); /* initialise SETT.GF et GRAPH.NF */
      }
      GRAPH.NF=SETT.GF->n;
    }

    switch(SETT.FORMAT){

    case F_standard:
    case F_userdot:
    case F_dot:
      if((SETT.VCOLOR&0x10)==0){ /* court-circuite l'affichage du graphe si "-vcolor list" */
        if(cpt>0) printf("%s\n",sep1); /* newline si fini avant la fin de ligne */
        if(SETT.FORMAT==F_standard){ /* fin si format standard */
          if(SETT.HEADER) Header(2);
          return;
        }

        if(SETT.POS||SETT.LABEL){ // affiche les labels des sommets (voir aussi ComputeName)
          // NB: si SETT.POS=1, alors Q->xpos/Q->ypos existent forcément
          w=PosAspect(Q);
          printf("\n");
          for(y=0;y<GRAPH.NF;y++){
            x=GRAPH.VF[y]; /* le sommet x existe */
            printf("%i [",GRAPH.V[x]);
            if(SETT.POS) printf("pos=\"%lf,%lf\"",w*Q->xpos[x],w*Q->ypos[x]);
            if(SETT.LABEL){
              VIDE(Q->name);
              if(abs(SETT.LABEL)==1){
                Q->code=QUERY_NAME;
                Q->i=x;
                Q->adj(Q); /* calcule Q->name */
              }
              if(SETT.POS && abs(SETT.LABEL)==3) sprintf(Q->name,"(%g,%g)",Q->xpos[x],Q->ypos[x]);
              printf("%s%slabel=\"%s\"",
                     SETT.POS?", ":"",
                     (SETT.LABEL<0)? "x": "",
                     !ESTVIDE(Q->name)? Q->name : "\\N");
            }
            printf("];\n");
          }
        }

        if(SETT.VSIZE&&(GRAPH.NF>0)){ /* taille en fonction du degré */
          double alpha,smin;
          ScanINC(&x,&z,&y); /* x=degmax, z=degmin */
          smin=SETT.POS?VSIZESTD:VSIZEXY;
          alpha=(x==z)? 0 : smin*(VSIZEK-1)/((double)(x-z));
          printf("\n");
          for(y=0;y<GRAPH.NF;y++){
            x=GRAPH.VF[y]; /* le sommet x existe */
            w=smin + alpha*(GRAPH.INC[x]-z);
            printf("%i [height=%.2lf, width=%.2lf];\n",GRAPH.V[x],w,w);
          }
        }
      } /* fin du if((SETT.VCOLOR&0x10)==0) ... */

      if(SETT.VCOLOR&&(GRAPH.NF>0)){ /* couleur des sommets */
        color c={0,0,0},*P; /* couleur noire par défaut */
        int *D;

        if(SETT.VCOLOR&0x8){ /* option "pal" on initialise la COLOR.PALETTE */
          COLOR.NPAL=(int)strlen(COLOR.PARAM_PAL);
          if(COLOR.NPAL==1) { /* COLOR.PARAM_PAL="x" alors COLOR.PARAM_PAL="xx" */
            COLOR.PARAM_PAL[1]=COLOR.PARAM_PAL[0];
            COLOR.PARAM_PAL[COLOR.NPAL=2]='\0';
          }
          ALLOC(COLOR.PALETTE,COLOR.NPAL); /* COLOR.PALETTE = tableau de COLOR.NPAL "color" */
          for(y=z=0;y<COLOR.NPAL;y++){ /* z=prochaine entrée libre dans COLOR.PALETTE */
            x=(int)(strchr(COLOR.COLOR_CHAR,COLOR.PARAM_PAL[y])-COLOR.COLOR_CHAR); /* x=index de la couleur */
            x/=sizeof(*COLOR.COLOR_CHAR); /* normalement inutile */
            if((0<=x)&&(x<COLOR.COLOR_NB)) COLOR.PALETTE[z++]=COLOR.COLOR_RGB[x]; /* on a trouvé la couleur */
          }
          if(z<2){ COLOR.PALETTE[0]=COLOR.PALETTE[1]=c; z=2; } /* si pas trouvé au moins 2 couleurs */
          COLOR.NPAL=z; /* COLOR.NPAL=nb de couleurs trouvées */
        }

        if(SETT.VCOLOR&0x17){ /* fonction de couleur: 1,2,3,4,5 ou "-vcolor list" */
          if((SETT.VCOLOR&0x7)>2){ /* si 3="degm", 4="randg"  ou 5="kcolor" */
            if((SETT.VCOLOR&0x7)==3){ /* si "degm" */
              int *T=Prune(SETT.GF,NULL,0);
              D=GreedyColor(SETT.GF,T); /* calcule les couleurs selon l'ordre T */
              y=1+SETT.GF->int1; /* y=nb de couleurs */
              free(T); /* on a plus besoin de T */
            }
            if((SETT.VCOLOR&0x7)==4){ /* si "randg" */
              NALLOCZ(int,T,GRAPH.NF,_i);
              Permute(T,GRAPH.NF); /* T=permutation aléatoire */
              D=GreedyColor(SETT.GF,T); /* calcule les couleurs selon l'ordre T */
              y=1+SETT.GF->int1; /* y=nb de couleurs */
              free(T); /* on a plus besoin de T */
            }
            if((SETT.VCOLOR&0x7)==5){ /* si "kcolor" */
              y=MEM(CPARAM,0,int); /* y=nb de couleur */
              D=kColor(SETT.GF,y);
              if(D==NULL){ ALLOCZ(D,GRAPH.NF,0); y=1; } /* pas trouvé -> une seule couleur */
            }
          }
          else{ /* si 1="deg" ou 2="degr" */
            ScanINC(&x,&z,&y); /* calcule x=degmax, z=degmin */
            y=x-z+1; /* y=nb a priori de couleurs nécessaires */
            ALLOCZ(D,GRAPH.NF,GRAPH.INC[GRAPH.VF[_i]]-z);
            if((SETT.VCOLOR&0x7)==2){ /* si "degr" */
              int *R=SortInt(D,NULL,Q->n,0,&y,SORT_INC_RANK);
              /* après SortInt(), y=nb de degré différents */
              free(D);
              D=R; /* on substitue R à D */
            }
          }
          /* ici D[x]=indice de la couleur du sommet x, et y=nb de couleurs */
          P=GradColor(COLOR.PALETTE,COLOR.NPAL,y); /* calcule une palette P de y couleurs. NB: ici COLOR.NPAL>1 */
          printf("\n");
          if(SETT.VCOLOR&0x10){ /* si "-vcolor list" */
            for(x=0;x<y;x++){
              c=P[x];
              for(z=0;z<COLOR.COLOR_NB;z++) /* on cherche c dans COLOR.COLOR_RGB */
                if((COLOR.COLOR_RGB[z].r==c.r)&&(COLOR.COLOR_RGB[z].g==c.g)&&(COLOR.COLOR_RGB[z].b==c.b)) break;
              printf("\t%i [pos=\"%i,0\", color=\"#%.02x%.02x%.02x\", label=\"%c\", fontcolor=%s];\n",
                     x,10+28*x,c.r,c.g,c.b,(z<COLOR.COLOR_NB)?COLOR.COLOR_CHAR[z]:' ',
                     (c.r+c.g+c.b<150)?"white":"black");
            }
          }else{ /* si pas "-vcolor list" */
            for(x=0;x<GRAPH.NF;x++){
              c=P[D[x]]; /* c=couleur du degré (ou du rang) de x */
              printf("%i [style=filled, fillcolor=\"#%02x%02x%02x\"];\n",GRAPH.V[GRAPH.VF[x]],c.r,c.g,c.b);
            }
          }

          free(D);
          free(P);
        }

        if(SETT.VCOLOR&0x8){
          free(COLOR.PALETTE); /* la COLOR.PALETTE ne sert plus à rien */
          COLOR.PALETTE=COLOR.COLOR_RGB; /* remet à la valeur par défaut, au cas où */
          COLOR.NPAL=COLOR.COLOR_NB; /* taille de la palette par défaut */
        }
      }

      printf("}\n"); /* si F_dot on ferme le "}" */
      if(SETT.HEADER) Header(2); /* affiche les arêtes */
      return;

    case F_no:
      if(SETT.HEADER) Header(3);
      return;

    case F_list:
      if(SETT.HEADER) Header(3);
      PrintGraphList(SETT.GF);
      return;

    case F_matrix:
    case F_smatrix:
      if(SETT.HEADER) Header(3);
      PrintGraphMatrix(SETT.GF);
      return;

    case F_xy:;
      char fmt[17]="%lf %lf\n"; // format d'affichage Q->xpos/Q->ypos par défaut , soit 6 digits
      if(SETT.HEADER) Header(3);
      if((Q->xpos==NULL)||(Q->ypos==NULL)) Erreur(8);
      printf("%i\n",GRAPH.NF); // nombre de sommets final
      if(SETT.ROUND>=DBL_DIG){ // par défaut vérifie si que coordonnées entières
        x=0; while(x<GRAPH.NF && Q->xpos[x]==floor(Q->xpos[x]) && Q->ypos[x]==floor(Q->ypos[x])) x++;
        if(x==GRAPH.NF) SETT.ROUND=0; // si que des coordonnées entières, on fait comme si SETT.ROUND=0
      }
      if(SETT.ROUND<DBL_DIG){ // construit le nouveau format
        int r=max(SETT.ROUND,0); // si SETT.ROUND<0 -> 0
        if(r<10){
          strcpy(fmt,"%.0*lf %.0*lf\n"); // remplace '*' par r
          fmt[3]=fmt[10]=(char)('0'+r);
        }else{
          strcpy(fmt,"%.0**lf %.0**lf\n"); // remplace '**' par r
          fmt[3]=fmt[11]=(char)('0'+(r/10));
          fmt[4]=fmt[12]=(char)('0'+(r%10));
        }
      }
      for(y=0;y<GRAPH.NF;y++){ // affiche les coordonnées au format fmt
        x=GRAPH.VF[y]; // le sommet x existe
        printf(fmt,Q->xpos[x],Q->ypos[x]);
      }
      return;

    case F_html:
      printf("]);\n\n"); // fin de E = {...}
      printf("var GRAPH.V = new vis.DataSet([\n");
      for(y=0;y<GRAPH.NF;y++){
        x=GRAPH.VF[y]; /* le sommet x existe */
        VIDE(Q->name);
        if(SETT.LABEL){
          if(abs(SETT.LABEL)==1){
            Q->code=QUERY_NAME;
            Q->i=x;
            Q->adj(Q); /* calcule Q->name */
          }
          if(SETT.POS && abs(SETT.LABEL)==3) sprintf(Q->name,"(%g,%g)",Q->xpos[x],Q->ypos[x]);
        }
        if(ESTVIDE(Q->name)) sprintf(Q->name,"%i",x);
        printf("{id: %i, %s: \"%s\"},\n",
               x,
               (SETT.LABEL)?"label":"title",
               Q->name);
      }
      printf("]);\n\n");
      printf("var container = document.getElementById('G');\n");
      printf("var data = { nodes: GRAPH.V, edges: E };\n");
      printf("var options = {\n");
      printf("  interaction: {\n");
      printf("    hover: true,\n");
      printf("    multiselect: true,\n");
      printf("    selectable: true\n");
      printf("    },\n");
      printf("  manipulation: { enabled: true },\n"); // pour l'edition
      printf("  layout: { randomSeed: %u },\n",SETT.SEED); // pour un dessin dépendant de la seed de gengraph
      printf("  nodes: {\n");
      printf("    shape: '%s',\n",(SETT.LABEL>0)?"ellipse":"dot");
      printf("    size: 11,\n"); // taille si pas de label interne
      printf("    color: {\n");
      printf("      border: 'black', background: '%s',\n",(SETT.LABEL>0)?"#dddddd":"black");
      printf("      highlight: { border: 'red', background: '#ff7f7f'},\n");
      printf("      hover: { border: 'blue', background: 'lightblue' }\n");
      printf("      }\n");
      printf("    },\n");
      printf("  edges: {\n");
      printf("    width: 2,\n");
      printf("    color: { color: 'black', highlight: 'red', hover: 'blue' }\n");
      printf("    }\n");
      printf("  };\n");
      printf("new vis.Network(container, data, options);\n");
      printf("\n</script>\n");
      printf("</body>\n");
      printf("</html>\n");
      return;

    default: Erreur(5); /* normalement sert à rien */

    }
    return; // termine QUERY_END


  case QUERY_ISOL: j=-1;
  case QUERY_ADJ:
    //-----------------------------------------
    // affichage à la volée: "i-j", "i" ou "-j"
    //-----------------------------------------

    if(SETT.CHECK){
      L1=Insert(L2=L1,i,T_NODE); // on ajoute i
      if(j>=0) L1=Insert(L2=L1,j,(Q->directed)?T_ARC:T_EDGE); // on ajoute ->j ou -j
      if(SETT.VCOLOR&0x10) return; /* ne rien faire d'autre si "-vcolor list".
                                 NB: SETT.CHECK>0 dans ce cas */
    }

    switch(SETT.FORMAT){

    case F_standard:
    case F_dot:
      if(j<0) last=-1; /* sommet isolé, donc last sera différent de i */
      if(i!=last) printf("%s%s",(cpt==0)?"":sep2,ComputeName(Q,i));
      last=j; /* si i=last, alors affiche -j ou ->j. Si j<0 alors last<0 */
      if(j>=0) printf("%s%s",sepe,ComputeName(Q,j));
      if(++cpt==SETT.WIDTH){
        cpt=0; last=-1;
        printf("%s\n",sep1);
      }
      return;
      /* si format matrix, smatrix etc., ne rien faire, c'est fait par QUERY_END */

    case F_userdot: // NB: ici on suppose que SETT.WIDTH=1
      if(j<0) printf("%s%s\n",ComputeName(Q,i),sep1); // sommet isolé
      else{
        Q->code=QUERY_DOT;
        if((USERDOT.i!=i)||(USERDOT.j!=j)) USERDOT.adj(Q); // l'arête n'a pas été calculée
        // ici l'arête i-j vient d'être calculée, il reste à la dessiner
        USERDOT.adj(Q);
      }
      return;

    case F_html: // NB: ici on suppose que SETT.WIDTH=1
      printf("{from: %i, to: %i},\n",i,j);
      return;

    }
    return; // termine QUERY_ADJ

  }
  return; // termine Out()
}


static inline double CheckProba(double const p)
/* Vérifie que p est bien une probabilité */
{
  if((p<0)||(p>1)) Erreur(38);
  return p;
}


/***********************************

           OPTIONS -ALGO

***********************************/


void PrintMorphism(string const s,const int* const P,int const n)
/*
  Affiche le tableau P de n éléments sous la forme:
  0->i0   1->i1 ... 7->i7
  8->i8   9->i9 ...
  ...
  où i_j=P[i].
*/
{
  int const k=8; /* nombre de "->" affichés par ligne */
  printf("%s",s); /* normalement printf(s) est ok, mais Warning sur certains systèmes */
  for(int i=0;i<n;i++)
    printf("%i->%i%s",i,P[i],(((i%k)<(k-1))&&(i<n-1))?"\t":"\n");
  return;
}


/***********************************

           FONCTIONS DE TESTS
              POUR -FILTER

***********************************/


int ftest_minus(graph* const G)
/*
  Retourne VRAI ssi G n'est pas dans la famille F, c'est-à-dire G
  n'est isomorphe à aucun graphe de F.
*/
{
  graph* F=MEM(FPARAM,0,graph*);
  if(F==NULL) return (G==NULL);

  int i,*P;
  for(i=0;i<F->f;i++){
    P=Isomorphism(G,F->G[i]);
    free(P);
    if(P!=NULL) return 0;
  }

  return 1;
}


int ftest_minus_id(graph* const G)
/*
  Retourne VRAI ssi F2 ne contient aucun graphe d'identifiant égale à
  celui de G. La complexité est en O(log|F2|). Il est important que F2
  soit triée par ordre croissant des ID.
*/
{
  graph* F=MEM(FPARAM,0,graph*);
  if(F==NULL) return 0;
  return (bsearch(&G,F->G,F->f,sizeof(graph*),fcmp_graphid)==NULL);
}


int ftest_unique(graph* const G)
/*
  Retourne VRAI ssi la sous-famille F allant des indices i+1 à F->f ne contient
  pas G, où i=MEM(FPARAM,0,int).

  Effet de bord: MEM(FPARAM,0,int) est incrémenté.
*/
{
  int i = (MEM(FPARAM,0,int) += 1);
  int *P;

  for(;i<SETT.FAMILY->f;i++){
    P=Isomorphism(G,SETT.FAMILY->G[i]);
    free(P);
    if(P!=NULL) return 0;
  }

  return 1;
}


int ftest_minor(graph* const G)
/*
  Retourne VRAI ssi H est mineur de G.
*/
{
  int *T=Minor(MEM(FPARAM,0,graph*),G);
  if(T==NULL) return 0;
  free(T);
  return 1;
}


int ftest_minor_inv(graph* const G)
{
  int *T=Minor(G,MEM(FPARAM,0,graph*));
  if(T==NULL) return 0;
  free(T);
  return 1;
}


int ftest_sub(graph* const G)
/*
  Retourne VRAI ssi H est sous-graphe de G avec même nb de sommets.
*/
{
  graph* C=Subgraph(MEM(FPARAM,0,graph*),G);
  if(C==NULL) return 0;
  free_graph(C);
  return 1;
}


int ftest_sub_inv(graph* const G)
{
  graph* C=Subgraph(G,MEM(FPARAM,0,graph*));
  if(C==NULL) return 0;
  free_graph(C);
  return 1;
}


int ftest_isub(graph* const G)
/*
  Retourne VRAI ssi H est sous-graphe induit de G.
*/
{
  int *C=InducedSubgraph(MEM(FPARAM,0,graph*),G);
  if(C==NULL) return 0;
  free(C);
  return 1;
}


int ftest_isub_inv(graph* const G)
{
  int *C=InducedSubgraph(G,MEM(FPARAM,0,graph*));
  if(C==NULL) return 0;
  free(C);
  return 1;
}


int ftest_iso(graph* const G)
/*
  Retourne VRAI ssi H est isomorphe à G. Aucun intérêt de faire
  programmer iso-inv.
*/
{
  int *T=Isomorphism(MEM(FPARAM,0,graph*),G);
  if(T==NULL) return 0;
  free(T);
  return 1;
}


int ftest_id(graph* const G)
{ return InRange(G->id,FPARAM); }


int ftest_vertex(graph* const G)
{ return InRange(G->n,FPARAM); }


int ftest_edge(graph* const G)
{ return InRange(nb_edges(G),FPARAM); }


int ftest_degmax(graph* const G)
{ return InRange(Degree(G,1),FPARAM); }


int ftest_degmin(graph* const G)
{ return InRange(Degree(G,0),FPARAM); }


int ftest_deg(graph* const G)
{ int u,b=1,n=G->n;
  for(u=0;(u<n)&&(b);u++) b=InRange(G->d[u],FPARAM);
  return b;
}


int ftest_degenerate(graph* const G)
{
  int x;
  free(Prune(G,&x,0));
  return InRange(x,FPARAM);
}


int ftest_gcolor(graph* const G)
{
  int *T=Prune(G,NULL,0);
  int *C=GreedyColor(G,T);
  free(T);
  free(C);
  return InRange(1+G->int1,FPARAM);
}


int ftest_component(graph* const G)
{
  param_dfs *p=dfs(G,0,NULL);
  int c=p->nc; /* nb de cc */
  free_param_dfs(p);
  return InRange(c,FPARAM);
}


int ftest_forest(graph* const G)
{
  param_dfs *p=dfs(G,0,NULL);
  int c=p->nc; /* nb de cc */
  free_param_dfs(p);
  return InRange(c,FPARAM)&&(nb_edges(G)==G->n-c);
}


int ftest_cutvertex(graph* const G)
{
  param_dfs *p=dfs(G,0,NULL);
  int x=p->na;
  free_param_dfs(p);
  return InRange(x,FPARAM);
}


int ftest_biconnected(graph* const G)
{
  param_dfs *p=dfs(G,0,NULL);
  int b=(p->nc==1)&&(p->na==0)&&(G->n>2);
  free_param_dfs(p);
  return b;
}


int ftest_ps1xx(graph* const G, int version)
{
  path *P=new_path(G,NULL,G->n);
  int v=PS1(G,P,version);
  free_path(P);
  return v;
}


int ftest_ps1(graph* const G) { return ftest_ps1xx(G,0); }
int ftest_ps1b(graph* const G) { return ftest_ps1xx(G,1); }
int ftest_ps1c(graph* const G) { return ftest_ps1xx(G,2); }
int ftest_ps1x(graph* const G) { return ftest_ps1xx(G,3); }

int ftest_radius(graph* const G)
{
  param_bfs *p;
  int const n=G->n;
  int x=n,u;

  for(u=0;u<n;u++){
    p=bfs(G,u,NULL);
    if(x>=0){
      if(p->n<n) x=-1;
      else x=min(x,p->radius);
    }
    free_param_bfs(p);
  }
  return InRange(x,FPARAM);
}


int ftest_girth(graph* const G)
{
  param_bfs *p;
  int x=1+G->n,u;
  int const n=G->n;
  for(u=0;u<n;u++){
    p=bfs(G,u,NULL);
    if(p->cycle>0) x=min(x,p->cycle);
    free_param_bfs(p);
  }
  if(x>n) x=-1;
  return InRange(x,FPARAM);
}


int ftest_diameter(graph* const G)
{
  param_bfs *p;
  int x=-1,u;
  int const n=G->n;
  for(u=0;u<n;u++){
    p=bfs(G,u,NULL);
    if(p->n==n) x=max(x,p->radius);
    free_param_bfs(p);
  }
  return InRange(x,FPARAM);
}


int ftest_hyper(graph* const G)
{
  param_bfs *p;
  int const n=G->n;
  int u,v,x,y,d1,d2,d3,h=0;
  NALLOC(int*,D,n);

  /* calcule la matrice de distance D[][] */
  for(u=0;u<n;u++){
    p=bfs(G,u,NULL); // Dijkstra
    D[u]=p->D;
    if(p->n<n){ /* remplace -1 par +∞ */
      for(v=0;v<n;v++) if(p->D[v]<0) p->D[v]=INT_MAX;
    }
    p->D=NULL;
    free(p); /* efface p, mais pas p->D */
  }

  /* pour tous les quadruplets {u,v,x,y} */
  for(u=0;u<n;u++)
    for(v=u+1;v<n;v++)
      for(x=v+1;x<n;x++)
        for(y=x+1;y<n;y++){
          d1=D[u][v]+D[x][y];
          d2=D[u][x]+D[v][y];
          d3=D[u][y]+D[v][x];
          if(d1<d2) SWAP(d1,d2);
          if(d1<d3) SWAP(d1,d3);
          if(d2<d3) d2=d3; /* on se fiche de d3 */
          if(d1-d2>h) h=d1-d2;
        }

  FREE2(D,n); /* efface la matrice de distances */
  if(h==INT_MAX) h=-1; /* cela ne peut jamais arriver */
  return InRange(h,FPARAM);
}


int ftest_tw(graph* const G)
{ return InRange(Treewidth(G,1),FPARAM); }


int ftest_tw2(graph* const G)
{ return (Treewidth(G,0)<=2); }


int ftest_rename(graph* const G)
{
  G->id=SETT.SHIFT++;
  return 1;
}


graph* Filter(const graph* const F,test* const f,int const code){
/*
  Etant donnée une famille de graphes et une fonction de test f,
  renvoie une sous-famille de graphes G de F telle que f(G) est
  vraie (si code=0) ou faux (si code=1). Attention! si on libère F,
  cela détruit la sous-famille renvoyée.

  Effet de bord: si SETT.PVALUE est vrai, alors dans les graphes filtrés
  G on met dans G->int1 la valeur du paramètre, CVALUE.
*/
  if((F==NULL)||(F->f==0)) return NULL;
  int i,j,n=F->f;

  graph* const R=new_graph(0);
  ALLOC(R->G,n); /* a priori R est de même taille que F */

  for(i=j=0;i<n;i++){
    if(f(F->G[i])^code){
      R->G[j++]=F->G[i];
      if(SETT.PVALUE) F->G[i]->int1=CVALUE;
    }
  }

  REALLOC(R->G,j);
  R->f=j;
  return R;
}


graph* Graph2Family(graph* const G)
/*
  Renvoie une famille composée d'un seul graphe G.
  Effet de bord: met G->id=0.
*/
{
  graph* const F=new_graph(0);
  ALLOC(F->G,1);
  F->G[0]=G;
  F->f=1;
  G->id=0;
  return F;
}


void ApplyFilter(int const code,int const index)
/*
  Applique le filtre SETT.FTEST (avec le code=0 ou 1) à la famille de
  graphes SETT.FAMILY (pouvant consiter en un graphe seul), et affiche la
  famille résultante. On affiche aussi le nombre de graphes obtenus et
  la ligne de commande (sous forme de commentaire). Si index>=0, alors
  ARGV[index] donne le paramètre.

  Effet de bord: SETT.FAMILY est libérée.
*/
{
  graph* R;
  int i;

  if(SETT.FAMILY->f==0) SETT.FAMILY=Graph2Family(SETT.FAMILY); /* transforme en famille si graphe simple */
  R=Filter(SETT.FAMILY,SETT.FTEST,code); /* calcule la sous-famille */

  printf("// #graphs: %i\n// generated by:",(R==NULL)?0:R->f);
  for(i=0;i<ARGC;i++) printf(" %s",ARGV[i]);
  printf("\n");
  if((index>=0)&&(SETT.PVALUE)) /* on affiche la valeur de chaque graphe */
    for(i=0;i<R->f;i++)
      printf("[%i] %s: %i\n",R->G[i]->id,ARGV[index],R->G[i]->int1);
  else PrintGraph(R); /* ou bien on affiche le graphe */

  /* ! aux free() de famille de graphes ! */
  free_graph(SETT.FAMILY); /* libère en premier la famille */
  free(R->G); /* libère la sous-famille */
  free(R);
  return;
}


void RS_Start(string const nom,string const type,graph* const G)
/*
  Partie commune à tous les schémas de routage.
  - nom: est le nom du schéma
  - type: sa catégorie (name-independent ...)
  - G: le graphe sur lequel le schéma doit être appliqué
*/
{
  printf("\nROUTING SCHEME\n");
  BARRE;
  printf("- name: %s\n",nom);
  printf("- type: %s\n",type);
  printf("- command: %s\n",MakeCMD(NULL,0,ARGC)); // ne pas libérer ce pointeur
  printf("- date: %s\n",DateHeure());
  printf("- seed: %u\n",SETT.SEED);
  printf("- time for loading/generating the graph: %s\n",TopChrono(1));
  if(nb_edges(G)<1) Erreur(36); // il faut au moins 1 arête
  param_dfs *X=dfs(G,0,NULL);
  int c=X->nc;
  free_param_dfs(X);
  if(c!=1) Erreur(11); // il doit être connexe
  printf("- checking connectivity: Ok (%s)\n",TopChrono(1));
  int *R=SortGraph(SETT.GF,1);
  printf("- checking graph type: simple and undirected (%s)\n",TopChrono(1));
  printf("- #nodes: %i\n",G->n);
  printf("- #edges: %i\n",G->m); // G->m est a jour
  printf("- average degree: %.2lf\n",(double)(G->m<<1)/(double)G->n);
  if(!R[6]) Erreur(31); /* le graphe doit être simple */
  string s;
  char t[128];
  s="?";
  if(SETT.HASH==H_MIX)     s="mix";
  if(SETT.HASH==H_PRIME)   s="prime";
  if(SETT.HASH==H_SHUFFLE) s="shuffle";
  if(SETT.HASH==H_MOD)     s="mod";
  printf("- hash: %s\n",s);
  s="?";
  if(SCENARIO.mode==SC_NONE)   s="none";
  if(SCENARIO.mode==SC_ALL)    s="all";
  if(SCENARIO.mode==SC_NPAIRS) s="n pairs";
  if(SCENARIO.mode==SC_PAIR)   s="pair";
  if(SCENARIO.mode==SC_EDGES)  s="edges";
  if(SCENARIO.mode==SC_ONE)    s="one-to-all";
  if(SCENARIO.mode==SC_UV)     s="u->v";
  if(SCENARIO.mode==SC_UNTIL){ sprintf(t,"until stretch ≥ %g",SCENARIO.stretch);s=t;}
  printf("- scenario: %s\n",s);
  return;
}


/***********************************

               MAIN

***********************************/

int main(int const argc, cstring argv[])
{

  DEBUG(

        // précaution utile car sinon on peut chercher longtemps une
        // erreur alors qu'elle provient simplement d'effets de bord
        // liée au débugage potentiellement étrange dans certaines
        // situations

        fprintf(stderr,"//////////////////////////////////////\n");
        fprintf(stderr,"//!!! WARNING !!! DEBUGGING MODE !!!//\n");
        fprintf(stderr,"//////////////////////////////////////\n");

        );

  ARGC=argc;
  ARGV=argv;

  if(ARGC==1) Help(0);   /* aide si aucun argument */

  /* initialisations */

  TopChrono(0); /* intialise tous les chronomètres internes */
  VIDE(COLOR.PARAM_PAL);
  SETT.SEED=arc4random()&0xFFFF; // initialisation vraiment aléatoire sur 16 bits
  srandom(SETT.SEED); // seed sur 16 bits plus facile à recopier à la main
  query *Q=new_query(); /* pour les entrées/sorties d'une fonction d'adjacence */
  int i,j,k,t;

  /******************************************************************

                 ANALYSE DE LA LIGNE DE COMMANDE

    o Il faut éviter de faire des traitements trop coûteux en
      temps/mémoire dans l'analyse de la ligne de commande car on peut
      être amené à la refaire une deuxième fois à cause des alias, les
      options comme -visu, -maincc, -format dot<type> qui causent la
      réécriture puis la ré-analyse de la nouvelle ligne de commande.

    o Il faut éviter d'utiliser random() dans l'analyse de la ligne de
      commande, car si l'option -seed est présente, le comportement
      dépendra de sa position dans la ligne de commande.  Cependant,
      dans certains cas comme "caterpillar" cela est inévitable.

    o Il y a essentiellement quatre cas de figure pour la lecture
      d'arguments ou d'options de la ligne de commande. Il faut
      respecter la structure suivante pour que l'aide en ligne
      fonctionne bien et pour éviter les "Segmentation fault" lors de
      lecture d'argument. Cela arrive dès qu'on essaye de faire
      EQUAL("...") avec une valeur de i en dehors de ARGV[]. En
      général, il faut éviter de faire un "i++" ou un "GetArgInc(&i)"
      suivit d'un EQUAL("...").

      1. option ou graphe avec au moins un argument:

         if EQUAL("kpage"){ i++;
           Q->adj=kpage;
           Q->param[0]=atoi(GetArgInc(&i));
           Q->param[1]=atoi(GetArgInc(&i));
           ...
           goto fin;
         }

      2. option ou graphe sans argument attendu:

         if EQUAL("tutte"){ CheckHelp(&i);
           Q->adj=tutte;
           goto fin;
         }

      3. option avec une ou plusieurs variantes (de type 1, 2 ou 3):

         if EQUAL("-xy"){ NextArg(&i);
           if EQUAL("load"){ ...; goto fin; }
           if EQUAL("unif"){ ...; goto fin; }
           ...
           Erreur(...);
         }

      4. option avec plusieurs variantes et argument:

         if EQUAL("-xy"){ i++;
           Q->param[0]=atoi(GetArgInc(&i));
           i--;NextArg(&i);
           if EQUAL("load"){ ...; goto fin; }
           if EQUAL("unif"){ ...; goto fin; }
           ...
           Erreur(...);
         }

  ******************************************************************/

  i=1; /* on démarre avec le 1er argument */
  while(i<ARGC){

    /*****************/
    /* les aides ... */
    /*****************/

    if EQUAL("-help"){ CheckHelp(&i); i--; }
    if(EQUAL("-help")||EQUAL("?")) Help(i);
    if EQUAL("-list"){ CheckHelp(&i); ListGraphs(); }
    if EQUAL("-version"){ CheckHelp(&i); Version(); }

    j=i; /* mémorise i pour savoir si on a réussit à lire au moins une
            option ou un graphe */

    /***********************/
    /* les options -xxx... */
    /***********************/

    if EQUAL("-visu") Visu(i);     /* se termine par system() & exit() */
    if EQUAL("-visuh") Visuh(i);   /* se termine par system() & exit() */
    if EQUAL("-maincc") MainCC(i); /* se termine par system() & exit() */
    if EQUAL("-not"){ Q->not=!Q->not; goto param0; }
    if EQUAL("-permute"){ SETT.PERMUTE=1; goto param0; }
    if EQUAL("-undirected"){ Q->directed=Q->loop=0; goto param0; }
    if EQUAL("-directed")  { Q->directed=Q->loop=1; goto param0; }
    if EQUAL("-header"){ SETT.HEADER=1; goto param0; }
    if EQUAL("-vsize"){ SETT.VSIZE=1; goto param0; }
    if EQUAL("-fast"){ SETT.FAST=1; goto param0; }
    if EQUAL("-loop"){ i++;
        Q->loop=atoi(GetArgInc(&i));
        goto fin;
      }
    if EQUAL("-seed"){ i++;
        srandom(SETT.SEED=atoi(GetArgInc(&i)));
        goto fin;
      }
    if EQUAL("-width"){ i++;
        SETT.WIDTH=max(atoi(GetArgInc(&i)),0);
        goto fin;
      }
    if EQUAL("-shift"){ i++;
        SETT.SHIFT=atoi(GetArgInc(&i));
        if(SETT.SHIFT<0) Erreur(6);
        goto fin;
      }
    if EQUAL("-pos"){ i++;
        SETT.POS=atoi(GetArgInc(&i));
        goto fin;
      }
    if EQUAL("-label"){ i++;
        SETT.LABEL=atoi(GetArgInc(&i));
        goto fin;
      }
    if EQUAL("-dot"){ NextArg(&i);
        if EQUAL("len"){ i++;
            LEN=atof(GetArgInc(&i));
            goto fin;
          }
        if EQUAL("filter"){ i++;
            SETT.DOTFILTER=GetArgInc(&i); /* pointe sur le nom du filtre */
            goto fin;
          }
        if EQUAL("scale"){ i++;
            SETT.DOTSCALE=GetArgInc(&i); /* pointe sur la/les valeurs */
            goto fin;
          }
        if EQUAL("dir"){ i++;
            SETT.DOTDIRTYPE=GetArgInc(&i); /* pointe sur le dirType */
            goto fin;
          }
        if EQUAL("attr"){ i++;
            if(SETT.DOTATTR) Erreur(51); /* une seule option possible */
            SETT.DOTATTR=GetArgInc(&i); /* pointe sur l'attribut */
            goto fin;
          }
        Erreur(49);
        goto fin;
      }
    if EQUAL("-norm"){ NextArg(&i);
        SETT.NORM=NORM_FAIL;
        if EQUAL("L1")    SETT.NORM=NORM_L1;
        if EQUAL("L2")    SETT.NORM=NORM_L2;
        if EQUAL("Lmax")  SETT.NORM=NORM_LMAX;
        if EQUAL("Lmin")  SETT.NORM=NORM_LMIN;
        if EQUAL("hyper") SETT.NORM=NORM_HYPER;
        if EQUAL("poly"){ i++;
            SETT.NORM=NORM_POLY;
            SETT.NORM_poly=atoi(GetArgInc(&i));
            if(SETT.NORM_poly<3) SETT.NORM=NORM_L2;
            goto fin;
          }
        if(SETT.NORM==NORM_FAIL) Erreur(43);
        i++;
        goto fin;
      }
    if EQUAL("-delv"){ i++;
        SETT.DELV=atof(GetArgInc(&i));
        if(SETT.DELV>1) SETT.DELV=1;
        goto fin;
      }
    if EQUAL("-dele"){ i++;
        SETT.DELE=CheckProba(atof(GetArgInc(&i)));
        goto fin;
      }
    if EQUAL("-redirect"){ i++;
        SETT.REDIRECT=CheckProba(atof(GetArgInc(&i)));
        goto fin;
      }
    if EQUAL("-caption"){ i++;
        cstring c=GetArgInc(&i); // lecture de la légende
        if(SETT.CAPTION) free(SETT.CAPTION); // si SETT.CAPTION déjà allouée
        string s=strdup(c);
        k=gsub(s,"%SEED","%u");
        if(k>1) { free(s); Erreur(35); }
        if(k==1) { SETT.CAPTION = my_asprintf(s, SETT.SEED); free(s); }
        if(k==0) SETT.CAPTION = s;
        goto fin;
      }
    if EQUAL("-variant"){ i++;
        if(SETT.VARIANT) Erreur(52); // présence d'une autre option -variant
        SETT.VARIANT=atoi(GetArgInc(&i));
        goto fin;
      }
    if EQUAL("-vcolor"){ NextArg(&i);
        /* bits 0-2: codage de la fonction de couleur=1,2,3,4,5
           bit 3: "pal"
           bit 4: "list" */
        if EQUAL("deg"){ i++; SETT.VCOLOR=(SETT.VCOLOR|0x7)^0x7; /* efface les 3 derniers bits */
            SETT.VCOLOR |= 1; goto fin; }
        if EQUAL("degr"){ i++; SETT.VCOLOR=(SETT.VCOLOR|0x7)^0x7;
            SETT.VCOLOR |= 2; goto fin; }
        if EQUAL("degm"){ i++; SETT.VCOLOR=(SETT.VCOLOR|0x7)^0x7;
            SETT.VCOLOR |= 3; SETT.CHECK=max(SETT.CHECK,CHECK_ON); goto fin; }
        if EQUAL("randg"){ i++; SETT.VCOLOR=(SETT.VCOLOR|0x7)^0x7;
            SETT.VCOLOR |= 4; SETT.CHECK=max(SETT.CHECK,CHECK_ON); goto fin; }
        if EQUAL("kcolor"){ i++; SETT.VCOLOR=(SETT.VCOLOR|0x7)^0x7;
            SETT.VCOLOR |= 5; SETT.CHECK=max(SETT.CHECK,CHECK_ON);
            if(CPARAM==NULL) ALLOC(CPARAM,PARAMSIZE);
            MEM(CPARAM,0,int)=atoi(GetArgInc(&i)); /* CPARAM[0]=ARGV[i] */
            goto fin; }
        if EQUAL("pal"){ NextArg(&i); /* teste si arg après pal existe bien */
            SETT.VCOLOR |= 0x8; /* set bit-3 */
            if(strlen(ARGV[i])>=(int)(sizeof(COLOR.PARAM_PAL)/sizeof(char))) Erreur(20);
            strcpy(COLOR.PARAM_PAL,GetArgInc(&i)); /* COLOR.PARAM_PAL=ARGV[i] */
            goto fin; }
        if EQUAL("list"){ i++;
            SETT.VCOLOR |= 0x10;
            SETT.CHECK=max(SETT.CHECK,CHECK_ON);
            SETT.FORMAT = F_dot;
            goto fin; }
        Erreur(9);
      }
    if EQUAL("-format"){ NextArg(&i);
        SETT.FORMAT=-1; /* sentiennelle pour savoir si on a trouvé le SETT.FORMAT */
        if EQUAL("standard") SETT.FORMAT=F_standard;
        if EQUAL("xy")       SETT.FORMAT=F_xy;
        if EQUAL("no")       SETT.FORMAT=F_no;
        if EQUAL("userdot"){ SETT.FORMAT=F_userdot; SETT.WIDTH=1; }
        if EQUAL("html")   { SETT.FORMAT=F_html; SETT.WIDTH=1; }
        if EQUAL("matrix") { SETT.FORMAT=F_matrix; SETT.CHECK=max(SETT.CHECK,CHECK_ON);}
        if EQUAL("smatrix"){ SETT.FORMAT=F_smatrix;SETT.CHECK=max(SETT.CHECK,CHECK_ON);}
        if EQUAL("list")   { SETT.FORMAT=F_list;   SETT.CHECK=max(SETT.CHECK,CHECK_ON);}
        if EQUAL("vertex"){ i++;
            SETT.FORMAT=F_list;
            SETT.CHECK=max(SETT.CHECK,CHECK_ON);
            SETT.VERTEX0=atoi(GetArgInc(&i));
            i--;
          }
        if PREFIX("dot"){ /* si "dot" ou "dot<type>" */
            if EQUAL("dot") SETT.FORMAT=F_dot; /* si "dot" seul */
            else PipeDot(i); /* se termine par system() & exit() */
          }
        if(SETT.FORMAT<0) Erreur(5); /* le format n'a pas été trouvé */
        i++;
        goto fin;
      }
    if EQUAL("-xy"){ NextArg(&i);
        SETT.POS=1; /* il faut SETT.POS=1 */
        if EQUAL("unif"){ CheckHelp(&i);
            SETT.XYtype=XY_UNIF;
            goto fin;
          }
        if EQUAL("load"){ i++;
            SETT.XYtype=XY_FILE;
            SETT.FILEXY=GetArgInc(&i); /* pointe sur le nom du fichier */
            goto fin;
          }
        if EQUAL("noise"){ i++;
            SETT.XYnoiser=atof(GetArgInc(&i));
            SETT.XYnoisep=atof(GetArgInc(&i));
            goto fin;
          }
        if EQUAL("box"){ i++;
            SETT.BOXX=atof(GetArgInc(&i));
            SETT.BOXY=atof(GetArgInc(&i));
            goto fin;
          }
        if EQUAL("seed"){ i++;
            SETT.XYseedk=atoi(GetArgInc(&i));
            SETT.XYpower=atof(GetArgInc(&i));
            SETT.XYtype=XY_PLAW;
            goto fin;
          }
        if EQUAL("hyper"){ i++;
            SETT.XYpower=atof(GetArgInc(&i));
            SETT.XYtype=XY_HYPER;
            goto fin;
          }
        if EQUAL("round"){ i++;
            SETT.ROUND=min(atoi(GetArgInc(&i)),DBL_DIG);
            goto fin;
          }
        if EQUAL("mesh"){ i++;
            SETT.ROUND=0; /* a priori coordonnées entières dans ce cas */
            SETT.XYtype=XY_MESH;
            SETT.Xmesh=atoi(GetArgInc(&i));
            SETT.Ymesh=atoi(GetArgInc(&i));
            goto fin;
          }
        if EQUAL("grid"){ i++;
            SETT.XYgrid=atoi(GetArgInc(&i));
            goto fin;
          }
        if EQUAL("ratio"){ i++;
            SETT.XYratio=atof(GetArgInc(&i));
            goto fin;
          }
        if EQUAL("vsize"){ i++;
            SETT.XYvsize=atof(GetArgInc(&i));
            goto fin;
          }
        if EQUAL("polygon"){ i++;
            SETT.XYtype=XY_RPOLY;
            SETT.XYpoly=atoi(GetArgInc(&i));
            goto fin;
          }
        if EQUAL("surface"){ NextArg(&i);
            cstring s=NULL; // s=signature
            if EQUAL("square")     s="bb";
            if EQUAL("plane")      s="bb";
            if EQUAL("cylinder")   s="hb";
            if EQUAL("mobius")     s="cb";
            if EQUAL("torus")      s="hh";
            if EQUAL("klein")      s="ch";
            if EQUAL("projective") s="cc";
            if(s) i++; else s=GetArgInc(&i);
            int g=0,v; // g=taille de la signature
            while(s[g]){
              v=2; // sentinelle
              if(s[g]=='b') v=0;  // border
              if(s[g]=='h') v=+1; // handle
              if(s[g]=='c') v=-1; // crosscap
              if(v==2) Erreur(45); // caractère non reconnu
              SETT.XYsurface[g++]=v;
              if(g>SURFACEMAX) Erreur(45); // trop grand
            }
            if(g%2) Erreur(45); // problème si g est impaire
            SETT.XYsurfacesize=g;
            SETT.XYtype=XY_RPOLY; // génération dans un polygone
            SETT.XYpoly=2*g; // nombre de cotés du polygone = genre
            SETT.XYratio=1; // polygone régulier
            goto fin;
          }
        if EQUAL("zero"){ CheckHelp(&i);
            SETT.XYzero=1;
            goto fin;
          }
        if EQUAL("border"){ CheckHelp(&i);
            SETT.XYborder=1;
            goto fin;
          }
        if EQUAL("permutation"){ CheckHelp(&i);
            SETT.ROUND=0; /* a priori coordonnées entières dans ce cas */
            SETT.XYtype=XY_PERM;
            goto fin;
          }
        if EQUAL("circle"){ CheckHelp(&i);
            SETT.XYtype=XY_CIRCLE;
            goto fin;
          }
        if EQUAL("cycle"){ CheckHelp(&i);
            SETT.XYtype=XY_CYCLE;
            goto fin;
          }
        if EQUAL("disk") { CheckHelp(&i);
            SETT.XYtype=XY_DISK;
            goto fin;
          }
        if EQUAL("convex"){ CheckHelp(&i);
            SETT.XYtype=XY_CONVEX;
            goto fin;
          }
        if EQUAL("convex2"){ CheckHelp(&i);
            SETT.XYtype=XY_CONVEX2;
            goto fin;
          }
        if EQUAL("unique"){ CheckHelp(&i);
            SETT.XYunique=1;
            goto fin;
          }
        Erreur(1); /* l'option après -xy n'a pas été trouvée */
      }
    if EQUAL("-filter"){ NextArg(&i);
        SETT.FAMILY=File2Graph(ARGV[i],2); /* lit une famille ou un graphe */
        if(FPARAM==NULL) ALLOC(FPARAM,PARAMSIZE);
        SETT.PVALUE=0; /* par défaut, on affiche pas "value" mais les graphes */
        NextArg(&i);
        if EQUAL("not"){ k=1; NextArg(&i); } else k=0;
         /* vérifie s'il y a bien un autre argument */
        if EQUAL("rename"){
            SETT.FTEST=ftest_rename;
            i++;
            SETT.SHIFT=atoi(GetArgInc(&i));
            ApplyFilter(0,-1);
            goto fin;
          }
        if EQUAL("biconnected"){
            SETT.FTEST=ftest_biconnected;
          filter0:
            i++;
            ApplyFilter(k,-1);
            goto fin;
          }
        if EQUAL("id"){
            SETT.FTEST=ftest_id;
          filter1:
            i++;
            ReadRange(GetArgInc(&i),FPARAM);
            ApplyFilter(k,i-2);
            goto fin;
          }
        int c; /* code pour File2Graph() */
        if EQUAL("minor"){
            SETT.FTEST=ftest_minor;
            c=34; /* détection du shift et charge toujours un graphe */
          filter2:
            i++;
            MEM(FPARAM,0,graph*)=File2Graph(GetArgInc(&i),c);
            ApplyFilter(k,-1);
            free_graph(MEM(FPARAM,0,graph*));
            goto fin;
          }

        if EQUAL("ps1x"){ i++;
            SETT.FTEST=ftest_ps1x;
            MEM(CPARAM,0,int)=atoi(GetArgInc(&i));
            for(c=MEM(CPARAM,0,int);c>=1;c--){ /* met les arguments à l'envers */
              MEM(CPARAM,(2*c-1)*sizeof(int),int)=atoi(GetArgInc(&i));
              MEM(CPARAM,(2*c)*sizeof(int),int)=atoi(GetArgInc(&i));
            }
            i--;
            goto filter0;
          }
        if EQUAL("ps1"){ SETT.FTEST=ftest_ps1; goto filter0; }
        if EQUAL("ps1b"){ SETT.FTEST=ftest_ps1b; goto filter0; }
        if EQUAL("ps1c"){ SETT.FTEST=ftest_ps1c; goto filter0; }
        if EQUAL("tw2"){ SETT.FTEST=ftest_tw2; goto filter0; }
        if EQUAL("unique"){ SETT.FTEST=ftest_unique; MEM(FPARAM,0,int)=0; goto filter0; }
        if EQUAL("vertex"){ SETT.FTEST=ftest_vertex; goto filter1; }
        if(EQUAL("edge")||EQUAL("edges")){ SETT.FTEST=ftest_edge; goto filter1; }
        if EQUAL("deg"){ SETT.FTEST=ftest_deg; goto filter1; }
        if EQUAL("degenerate"){ SETT.FTEST=ftest_degenerate; goto filter1; }
        if EQUAL("degmax"){ SETT.FTEST=ftest_degmax; goto filter1; }
        if EQUAL("degmin"){ SETT.FTEST=ftest_degmin; goto filter1; }
        if EQUAL("gcolor"){ SETT.FTEST=ftest_gcolor; goto filter1; }
        if EQUAL("component"){ SETT.FTEST=ftest_component; goto filter1; }
        if EQUAL("cut-vertex"){ SETT.FTEST=ftest_cutvertex; goto filter1; }
        if EQUAL("radius"){ SETT.FTEST=ftest_radius; goto filter1; }
        if EQUAL("girth"){ SETT.FTEST=ftest_girth; goto filter1; }
        if EQUAL("diameter"){ SETT.FTEST=ftest_diameter; goto filter1; }
        if EQUAL("hyper"){ SETT.FTEST=ftest_hyper; goto filter1; }
        if EQUAL("tw"){ SETT.FTEST=ftest_tw; goto filter1; }
        if EQUAL("forest"){ SETT.FTEST=ftest_forest; goto filter1; }
        if EQUAL("minor-inv"){ SETT.FTEST=ftest_minor_inv; c=34; goto filter2; }
        if EQUAL("sub"){ SETT.FTEST=ftest_sub; c=34; goto filter2; }
        if EQUAL("sub-inv"){ SETT.FTEST=ftest_sub_inv; c=34; goto filter2; }
        if EQUAL("isub"){ SETT.FTEST=ftest_isub; c=34; goto filter2; }
        if EQUAL("isub-inv"){ SETT.FTEST=ftest_isub_inv; c=34; goto filter2; }
        if EQUAL("iso"){ SETT.FTEST=ftest_iso; c=34; goto filter2; }
        if EQUAL("minus"){ SETT.FTEST=ftest_minus; c=2; goto filter2; }
        if EQUAL("minus-id"){ SETT.FTEST=ftest_minus_id; c=10; goto filter2; }
        /* alias */
        if EQUAL("connected"){ SETT.FTEST=ftest_component;
            ReadRange("1",FPARAM); goto filter0; }
        if EQUAL("bipartite"){ SETT.FTEST=ftest_gcolor;
            ReadRange("<3",FPARAM); goto filter0; }
        if EQUAL("isforest"){ SETT.FTEST=ftest_forest;
            ReadRange("t",FPARAM); goto filter0; }
        if EQUAL("istree"){ SETT.FTEST=ftest_forest;
            ReadRange("1",FPARAM); goto filter0; }
        if EQUAL("cycle"){ SETT.FTEST=ftest_forest;
            k=1-k; ReadRange("t",FPARAM); goto filter0; }
        if EQUAL("all"){ SETT.FTEST=ftest_vertex;
            ReadRange("t",FPARAM); goto filter0; }
        Erreur(14); /* l'option après -filter n'a pas été trouvée */
      }
    if EQUAL("-check"){ NextArg(&i);
        if(SETT.CHECK>CHECK_ON) Erreur(27); /* on ne devrait jamais avoir deux fois -check */
        if(CPARAM==NULL) ALLOC(CPARAM,PARAMSIZE); /* alloue les paramètres */
        if EQUAL("bfs"){
            SETT.CHECK=CHECK_BFS;
          check0:
            i++;
            MEM(CPARAM,0,int)=atoi(GetArgInc(&i));
            goto fin;
          }
        if EQUAL("iso"){
            SETT.CHECK=CHECK_ISO;
          check1:
            MEM(CPARAM,0,int)=++i;
            GetArgInc(&i); /* pour vérifier si i existe */
            goto fin;
          }
        if(EQUAL("deg")||EQUAL("edge")||EQUAL("edges")){
          SETT.CHECK=CHECK_DEG;
        check_fin:
          i++;
          goto fin;
        }
        if EQUAL("paths"){ i++;
            SETT.CHECK=CHECK_PATHS;
            MEM(CPARAM,0,int)=atoi(GetArgInc(&i));
            MEM(CPARAM,sizeof(int),int)=atoi(GetArgInc(&i));
            goto fin;
          }
        if EQUAL("ps1x"){ i++;
            SETT.CHECK=CHECK_PS1x;
            MEM(CPARAM,0,int)=atoi(GetArgInc(&i));
            for(k=MEM(CPARAM,0,int);k>=1;k--){ /* met les arguments à l'envers */
              MEM(CPARAM,(2*k-1)*sizeof(int),int)=atoi(GetArgInc(&i));
              MEM(CPARAM,(2*k)*sizeof(int),int)=atoi(GetArgInc(&i));
            }
            goto fin;
          }
        if EQUAL("routing"){ NextArg(&i);
            SETT.FORMAT=F_no; /* pour tous les routing schemes */
            if EQUAL("hash"){ NextArg(&i);
                for(;;){ /* pour faire break (importants à cause des i++) */
                  if EQUAL("mix")    { NextArg(&i); SETT.HASH=H_MIX; break; }
                  if EQUAL("prime")  { NextArg(&i); SETT.HASH=H_PRIME; break; }
                  if EQUAL("shuffle"){ NextArg(&i); SETT.HASH=H_SHUFFLE; break; }
                  if EQUAL("mod")    { NextArg(&i); SETT.HASH=H_MOD; break; }
                  Erreur(40); /* option après "hash" non trouvé */
                }
              }
            SCENARIO.mode=SC_NONE; /* par défaut aucun scenario */
            SCENARIO.dist=1; /* par défaut on stocke les distance */
            if EQUAL("scenario"){ NextArg(&i);
                if EQUAL("nomem"){ NextArg(&i); SCENARIO.dist=0; }
                for(;;){ /* pour faire break (importants à cause des i++) */
                  if EQUAL("none")  { NextArg(&i); SCENARIO.mode=SC_NONE; break; }
                  if EQUAL("all")   { NextArg(&i); SCENARIO.mode=SC_ALL; break; }
                  if EQUAL("npairs"){ NextArg(&i); SCENARIO.mode=SC_NPAIRS; break; }
                  if EQUAL("edges") { NextArg(&i); SCENARIO.mode=SC_EDGES; break; }
                  if EQUAL("one")   { i++;
                      SCENARIO.mode=SC_ONE;
                      SCENARIO.u=atoi(GetArgInc(&i));
                      i--;NextArg(&i);
                      break;
                    }
                  if EQUAL("until"){ i++;
                      SCENARIO.mode=SC_UNTIL;
                      SCENARIO.stretch=atof(GetArgInc(&i));
                      i--;NextArg(&i);
                      break;
                    }
                  if EQUAL("pair"){ i++;
                      long p=atol(GetArgInc(&i));
                      SCENARIO.u=abs((int)p);
                      if(p<0L){
                        if(-p>(long)INT_MAX) Erreur(46);
                        SCENARIO.mode=SC_PAIR;
                      }else{
                        SCENARIO.mode=SC_UV;
                        SCENARIO.v=atoi(GetArgInc(&i));
                      }
                      i--;NextArg(&i);
                      break;
                    }
                  Erreur(41);
                }
              }
            if EQUAL("cluster"){ SETT.CHECK=CHECK_RS_CLUSTER; goto check0; }
            if EQUAL("dcr"){ SETT.CHECK=CHECK_RS_DCR; goto check0; }
            if EQUAL("agmnt"){ SETT.CHECK=CHECK_RS_AGMNT; goto check0; }
            if EQUAL("bc"){ SETT.CHECK=CHECK_RS_BC; goto check0; }
            if EQUAL("hdlbr"){ SETT.CHECK=CHECK_RS_HDLBR; goto check0; }
            if EQUAL("tzrplg"){ i++;
                SETT.CHECK=CHECK_RS_TZRPLG;
                MEM(CPARAM,0,double)=atof(GetArgInc(&i));
                goto fin;
              }
            Erreur(39);
          }
        if EQUAL("dfs"){ SETT.CHECK=CHECK_DFS; goto check0; }
        if EQUAL("bellman"){ SETT.CHECK=CHECK_BELLMAN; goto check0; }
        if EQUAL("kcolor"){ SETT.CHECK=CHECK_KCOLOR; goto check0; }
        if EQUAL("prune"){ SETT.CHECK=CHECK_PRUNE; SETT.FORMAT=F_no; goto check0; }
        if EQUAL("kcolorsat"){ SETT.CHECK=CHECK_KCOLORSAT; SETT.FORMAT=F_no; goto check0; }
        if EQUAL("kindepsat"){ SETT.CHECK=CHECK_KINDEPSAT; SETT.FORMAT=F_no; goto check0; }
        if EQUAL("subdiv"){ SETT.CHECK=CHECK_SUBDIV; SETT.FORMAT=F_no; goto check0; }
        if EQUAL("ball"){ SETT.CHECK=CHECK_BALL; goto check0; }
        //
        if(EQUAL("sub")||EQUAL("span")){ SETT.CHECK=CHECK_SUB; goto check1; }
        if EQUAL("isub"){ SETT.CHECK=CHECK_ISUB; goto check1; }
        if EQUAL("minor"){ SETT.CHECK=CHECK_MINOR; goto check1; }
        //
        if EQUAL("degenerate"){ SETT.CHECK=CHECK_DEGENERATE; goto check_fin; }
        if EQUAL("gcolor"){ SETT.CHECK=CHECK_GCOLOR; goto check_fin; }
        if EQUAL("ps1"){ SETT.CHECK=CHECK_PS1; goto check_fin; }
        if EQUAL("ps1b"){ SETT.CHECK=CHECK_PS1b; goto check_fin; }
        if EQUAL("ps1c"){ SETT.CHECK=CHECK_PS1c; goto check_fin; }
        if EQUAL("twdeg"){ SETT.CHECK=CHECK_TWDEG; goto check_fin; }
        if EQUAL("tw"){ SETT.CHECK=CHECK_TW; goto check_fin; }
        if EQUAL("girth"){ SETT.CHECK=CHECK_GIRTH; goto check_fin; }
        if EQUAL("info"){ SETT.CHECK=CHECK_INFO; SETT.FORMAT=F_no; goto check_fin; }
        if(EQUAL("simplify")){ SETT.CHECK=CHECK_SIMPLIFY; SETT.FORMAT=F_no; goto check_fin; }
        if EQUAL("stretch"){ SETT.CHECK=CHECK_STRETCH; goto check_fin; }
        if EQUAL("maincc"){ SETT.CHECK=CHECK_MAINCC; SETT.FORMAT=F_no; goto check_fin; }
        if(EQUAL("ncc")||EQUAL("connected")){ SETT.CHECK=CHECK_NCC; goto check_fin; }
        if EQUAL("diameter"){ SETT.CHECK=CHECK_DIAMETER; goto check_fin; }
        if EQUAL("volm"){ SETT.CHECK=CHECK_VOLM; goto check_fin; }
        if EQUAL("radius"){ SETT.CHECK=CHECK_RADIUS; goto check_fin; }
        Erreur(12); /* l'option après -check n'a pas été trouvée */
      }

    /*******************/
    /* graphes de base */
    /*******************/

    if EQUAL("tutte"){
        Q->adj=tutte;
      param0:
        CheckHelp(&i); /* CheckHelp() au lieu de i++ car aucun paramètre */
        goto fin;
      }
    if EQUAL("prime"){
        Q->adj=prime;
      param1:
        i++;
        Q->param[0]=atoi(GetArgInc(&i));
        goto fin;
      }
    if EQUAL("arboricity"){
        Q->adj=arboricity;
      param2:
        i++;
        Q->param[0]=atoi(GetArgInc(&i));
        Q->param[1]=atoi(GetArgInc(&i));
        goto fin;
      }
    if EQUAL("sat"){
        Q->adj=sat;
      param3:
        i++;
        Q->param[0]=atoi(GetArgInc(&i));
        Q->param[1]=atoi(GetArgInc(&i));
        Q->param[2]=atoi(GetArgInc(&i));
        goto fin;
      }
    if EQUAL("ringarytree"){
        Q->adj=ringarytree;
      param4:
        i++;
        Q->param[0]=atoi(GetArgInc(&i));
        Q->param[1]=atoi(GetArgInc(&i));
        Q->param[2]=atoi(GetArgInc(&i));
        Q->param[3]=atoi(GetArgInc(&i));
        goto fin;
      }
    if EQUAL("unok"){
        Q->adj=unok; SETT.POS=1;
      //param5: // non utilisé
        i++;
        Q->param[0]=atoi(GetArgInc(&i));
        Q->param[1]=atoi(GetArgInc(&i));
        Q->param[2]=atoi(GetArgInc(&i));
        Q->param[3]=atoi(GetArgInc(&i));
        Q->param[4]=atoi(GetArgInc(&i));
        goto fin;
      }
    if EQUAL("grid"){
        Q->adj=grid;
      param_grid: // "p_1 ... p_n ." -> param[0]=n, param[1..n] = p_i
        k=++i; while(strcmp(GetArgInc(&i),".")); // NB: i-k = taille séquence avec "."
        if(i-k>PARMAX) REALLOC(Q->param,i-k); // extension du tableau
        for(t=k;t<i;t++) Q->param[t-k+1]=atoi(ARGV[t]); // lit les valeurs
        Q->param[0]=i-k-1; // nombre de valeurs sans le "."
        goto fin;
      }
    if EQUAL("hypercube"){
        Q->adj=grid;
      param_hypercube:
        i++;
        int d=atoi(GetArgInc(&i));
        if(d+1>PARMAX){ free(Q->param); ALLOC(Q->param,d+1); }
        for(k=1;k<=d;k++) Q->param[k]=2;
        Q->param[0]=d;
        goto fin;
      }
    if EQUAL("udg"){ i++;
        Q->adj=udg; SETT.POS=1;
        Q->param[0]=atoi(GetArgInc(&i));
        Q->dparam[0]=atof(GetArgInc(&i));
        if(Q->dparam[0]<0) Q->dparam[0]=sqrt(log((double)Q->param[0])/(double)Q->param[0]);
        /* Threshold théorique rc (cf. [EMY07], Theorem 6 avec d=p=2):
           pour n=10,    rc=0.4798
           pour n=100,   rc=0.2145
           pour n=1000,  rc=0.08311
           pour n=10000, rc=0.03034
         */
        goto fin;
      }
    if EQUAL("squashed"){ i++;
        Q->adj=squashed;
        Q->param[0]=atoi(GetArgInc(&i));
        Q->param[1]=atoi(GetArgInc(&i));
        Q->dparam[0]=atof(GetArgInc(&i));
        if(Q->dparam[0]<0) Q->dparam[0]=1.0/3; /* proba par défaut */
        Q->dparam[0]=CheckProba(Q->dparam[0]);
        goto fin;
      }
    if EQUAL("rig"){ i++;
        Q->adj=rig;
        Q->param[0]=atoi(GetArgInc(&i));
        Q->param[0]=max(Q->param[0],1); /* n>0 */
        Q->param[1]=atoi(GetArgInc(&i));
        Q->param[1]=max(Q->param[1],1); /* k>0 */
        Q->dparam[0]=atof(GetArgInc(&i));
        if(Q->dparam[0]<0){
          Q->dparam[0]=log((double)Q->param[0])/(double)Q->param[1];
          if(Q->param[1]>Q->param[0]) Q->dparam[0]=sqrt(Q->dparam[0]/(double)Q->param[0]);
        }
        Q->dparam[0]=CheckProba(Q->dparam[0]); /* proba */
        goto fin;
      }
    if EQUAL("rplg"){ i++;
        Q->adj=rplg;
        Q->param[0]=atoi(GetArgInc(&i));
        Q->dparam[0]=atof(GetArgInc(&i));
        goto fin;
      }
    if EQUAL("thetagone"){ i++;
        Q->adj=thetagone; SETT.POS=1;
        Q->param[0]=atoi(GetArgInc(&i));
        Q->param[1]=atoi(GetArgInc(&i));
        Q->param[2]=atoi(GetArgInc(&i));
        Q->dparam[0]=CheckProba(atof(GetArgInc(&i)));
        goto fin;
      }
    if(EQUAL("deltohedron")||EQUAL("trapezohedron")){ i++;
        Q->adj=deltohedron;
        Q->param[0]=(atoi(GetArgInc(&i))<<1);
        goto fin;
      }
    if EQUAL("load"){
      param_load:
        i++;
        Q->adj=load;
        Q->sparam=strdup(GetArgInc(&i));
        goto fin;
      }
    if EQUAL("ngon2"){ i++;
        SETT.POS=1;
        Q->adj=ngon2;
        Q->sparam=strdup(GetArgInc(&i));
        Q->param[0]=strlen(Q->sparam)/2+1;
        if(t>PARMAX){ free(Q->param); ALLOC(Q->param,t); }
        for(k=1;k<=Q->param[0];k++) Q->param[k]=atoi(GetArgInc(&i)); // lit les valeurs
        goto fin;
      }
    if EQUAL("rlt"){ i++;
        Q->adj=rlt;
        SETT.POS=1; SETT.ROUND=0; SETT.XYtype=XY_MESH;
        Q->param[0]=SETT.Ymesh=atoi(GetArgInc(&i)); // nb de colonnes
        Q->param[1]=SETT.Xmesh=atoi(GetArgInc(&i)); // nb de lignes
        Q->param[2]=atoi(GetArgInc(&i));
        goto fin;
      }
    if EQUAL("alkane"){ NextArg(&i);
        Q->adj=alkane; SETT.LABEL=1;
        Q->param[0]=-1;
        if(EQUAL("normal")||EQUAL("no")) Q->param[0]=ALK_NOR;
        if(EQUAL("cyclo") ||EQUAL("cy")) Q->param[0]=ALK_CYC;
        if(EQUAL("iso")   ||EQUAL("is")) Q->param[0]=ALK_ISO;
        if(EQUAL("neo")   ||EQUAL("ne")) Q->param[0]=ALK_NEO;
        if(EQUAL("sec")   ||EQUAL("se")) Q->param[0]=ALK_SEC;
        if(EQUAL("tert")  ||EQUAL("te")) Q->param[0]=ALK_TER;
        if(Q->param[0]<0) Erreur(6);
        i++;
        Q->param[1]=atoi(GetArgInc(&i));
        goto fin;
      }
    if SUFFIX("ane"){
        Q->param[0]=ALK_NOR; Q->param[1]=-1;
        if PREFIX("cyclo-")  Q->param[0]=ALK_CYC;
        if PREFIX("iso-")    Q->param[0]=ALK_ISO;
        if PREFIX("neo-")    Q->param[0]=ALK_NEO;
        if PREFIX("sec-")    Q->param[0]=ALK_SEC;
        if PREFIX("tert-")   Q->param[0]=ALK_TER;
        if SUFFIX("ethane")  Q->param[1]=2; // "ethane" prefix de "methane"
        if SUFFIX("methane") Q->param[1]=1; // attention à l'ordre
        if SUFFIX("propane") Q->param[1]=3;
        if SUFFIX("butane")  Q->param[1]=4;
        if SUFFIX("pentane") Q->param[1]=5;
        if SUFFIX("hexane")  Q->param[1]=6;
        if SUFFIX("heptane") Q->param[1]=7;
        if SUFFIX("octane")  Q->param[1]=8;
        if SUFFIX("nonane")  Q->param[1]=9;
        if SUFFIX("alkane"){ i++; Q->param[1]=atoi(GetArgInc(&i)); }
        if(Q->param[1]>=0){ Q->adj=alkane; SETT.LABEL=1; goto param0; }
      }

    /* graphes de base avec type de paramètres déjà rencontrés */

    if EQUAL("clebsch"){ Q->adj=clebsch; goto param_hypercube; }
    if EQUAL("loadc"){ SETT.LOADC=1; SETT.FORMAT=F_no; goto param_load; }
    //
    if EQUAL("ring"){ Q->adj=ring; goto param_grid; }
    if EQUAL("cage"){ Q->adj=cage; goto param_grid; }
    if EQUAL("bdrg"){ Q->adj=bdrg; goto param_grid; }
    if EQUAL("fdrg"){ Q->adj=fdrg; goto param_grid; }
    if EQUAL("ggosset"){ Q->adj=ggosset; goto param_grid; }
    if EQUAL("rectree"){ Q->adj=rectree; goto param_grid; }
    if EQUAL("rpartite"){ Q->adj=rpartite; goto param_grid; }
    if EQUAL("aqua"){ Q->adj=aqua; Q->directed=1; goto param_grid; }
    if EQUAL("collatz"){ Q->adj=collatz; Q->directed=Q->loop=1; goto param_grid; }
    //
    if EQUAL("icosahedron"){ Q->adj=icosahedron; goto param0; }
    if EQUAL("rdodecahedron"){ Q->adj=rdodecahedron; goto param0; }
    if EQUAL("herschel"){ Q->adj=herschel; goto param0; }
    if EQUAL("goldner-harary"){ Q->adj=goldner_harary; goto param0; }
    if EQUAL("triplex"){ Q->adj=triplex; goto param0; }
    if EQUAL("jaws"){ Q->adj=jaws; goto param0; }
    if EQUAL("starfish"){ Q->adj=starfish; goto param0; }
    if EQUAL("fritsch"){ Q->adj=fritsch; goto param0; }
    if EQUAL("zamfirescu"){ Q->adj=zamfirescu; goto param0; }
    if EQUAL("hatzel"){ Q->adj=hatzel; goto param0; }
    if EQUAL("soifer"){ Q->adj=soifer; goto param0; }
    if EQUAL("poussin"){ Q->adj=poussin; goto param0; }
    if EQUAL("errera"){ Q->adj=errera; goto param0; }
    if EQUAL("kittell"){ Q->adj=kittell; goto param0; }
    if EQUAL("frucht"){ Q->adj=frucht; goto param0; }
    if EQUAL("moser"){ Q->adj=moser; goto param0; }
    if EQUAL("markstrom"){ Q->adj=markstrom; goto param0; }
    if EQUAL("robertson"){ Q->adj=robertson; goto param0; }
    if EQUAL("heawood4"){ Q->adj=heawood4; goto param0; }
    if EQUAL("wiener-araya"){ Q->adj=wiener_araya; goto param0; }
    if EQUAL("hgraph"){ Q->adj=hgraph; goto param0; }
    if(EQUAL("rgraph")||EQUAL("fish")){ Q->adj=rgraph; goto param0; }
    if EQUAL("cricket"){ Q->adj=cricket; goto param0; }
    if EQUAL("moth"){ Q->adj=moth; goto param0; }
    if EQUAL("dart"){ Q->adj=dart; goto param0; }
    if EQUAL("antenna"){ Q->adj=antenna; goto param0; }
    if EQUAL("suzuki"){ Q->adj=suzuki; goto param0; }
    if EQUAL("bull"){ Q->adj=bull; goto param0; }
    if EQUAL("harborth"){ Q->adj=harborth; goto param0; }
    if EQUAL("doily"){ Q->adj=doily; goto param0; }
    if EQUAL("schlafli"){ Q->adj=schlafli; goto param0; }
    //
    if EQUAL("gear"){ Q->adj=gear; goto param1; }
    if EQUAL("pstar"){ Q->adj=pstar; Q->param[1]=2; goto param1; }
    if EQUAL("paley"){ Q->adj=paley; goto param1; }
    if(EQUAL("comb")||EQUAL("centipede")){ Q->adj=comb; goto param1; }
    if EQUAL("sunlet"){ Q->adj=sunlet; goto param1; }
    if EQUAL("mycielski"){ Q->adj=mycielski; goto param1; }
    if EQUAL("treep"){ Q->adj=treep; goto param1; }
    if EQUAL("halin"){ Q->adj=halin; goto param1; }
    if EQUAL("windmill"){ Q->adj=windmill; goto param1; }
    if EQUAL("interval"){ Q->adj=interval; goto param1; }
    if EQUAL("circle"){ Q->adj=circle; goto param1; }
    if EQUAL("permutation"){ Q->adj=permutation; goto param1; }
    if EQUAL("pancake"){ Q->adj=pancake; goto param1; }
    if EQUAL("bpancake"){ Q->adj=bpancake; goto param1; }
    if EQUAL("crown"){ Q->adj=crown; goto param1; }
    if EQUAL("shuffle"){ Q->adj=shuffle; goto param1; }
    if EQUAL("flip"){ Q->adj=flip; goto param1; }
    if EQUAL("apollonian"){ Q->adj=apollonian; goto param1; }
    if EQUAL("flower_snark"){ Q->adj=flower_snark; goto param1; }
    if EQUAL("gabriel"){ Q->adj=gabriel; SETT.POS=1; goto param1; }
    if EQUAL("sgabriel"){ Q->adj=sgabriel; SETT.POS=1; /*SETT.FORMAT=F_userdot;*/ goto param1; }
    if EQUAL("rng"){ Q->adj=rng; SETT.POS=1; goto param1; }
    if EQUAL("mst"){ Q->adj=mst; SETT.POS=1; goto param1; }
    if EQUAL("mikado"){ Q->adj=mikado; SETT.POS=1; goto param1; }
    if EQUAL("antiprism"){ Q->adj=antiprism; Q->param[1]=1; goto param1; }
    if EQUAL("butterfly"){ Q->adj=butterfly; goto param1; }
    if EQUAL("matching"){ Q->adj=matching; goto param1; }
    if EQUAL("polygon"){ Q->adj=polygon; goto param1; }
    if EQUAL("cactus"){ Q->adj=cactus; goto param1; }
    if EQUAL("helm"){ Q->adj=helm; goto param1; }
    if EQUAL("haar"){ Q->adj=haar; goto param1; }
    if EQUAL("margulis"){ Q->adj=margulis; goto param1; }
    if EQUAL("parachute"){ Q->adj=parachute; goto param1; }
    if EQUAL("biggs"){ Q->adj=biggs; goto param1; }
    if EQUAL("tree_fibo"){ Q->directed=1; Q->adj=tree_fibo; goto param1; }
    //
    if EQUAL("kout"){ Q->adj=kout; goto param2; }
    if EQUAL("ktree"){ Q->adj=ktree; Q->param[2]=0; goto param2; }
    if EQUAL("gpetersen"){ Q->adj=gpetersen; goto param2; }
    if EQUAL("debruijn"){ Q->adj=debruijn; goto param2; }
    if EQUAL("kautz"){ Q->adj=kautz; goto param2; }
    if EQUAL("gpstar"){ Q->adj=gpstar; goto param2; }
    if EQUAL("hexagon"){ Q->adj=hexagon; goto param2; }
    if EQUAL("whexagon"){ Q->adj=whexagon; goto param2; }
    if EQUAL("hanoi"){ Q->adj=hanoi; goto param2; }
    if EQUAL("sierpinski"){ Q->adj=sierpinski; goto param2; }
    if EQUAL("banana"){ Q->adj=banana; goto param2; }
    if EQUAL("kpage"){ Q->adj=kpage; goto param2; }
    if EQUAL("line-graph"){ Q->adj=linegraph; goto param2; }
    if EQUAL("linial"){ Q->adj=linial; goto param2; }
    if EQUAL("linialc"){ Q->adj=linialc; goto param2; }
    if EQUAL("expander"){ Q->adj=expander; goto param2; }
    if EQUAL("fan"){ Q->adj=fan; goto param2; }
    if EQUAL("split"){ Q->adj=split; goto param2; }
    if EQUAL("behrend"){ Q->adj=behrend; goto param2; }
    if EQUAL("turan"){ Q->adj=turan; goto param2; }
    if EQUAL("klein"){ Q->adj=klein; SETT.POS=1; goto param2; }
    if EQUAL("knng"){ Q->adj=knng; SETT.POS=1; goto param2; }
    if EQUAL("tree_part"){ Q->directed=1; Q->adj=tree_part; goto param2; }
    if EQUAL("tree_binom"){ Q->directed=1; Q->adj=tree_binom; goto param2; }
    //
    if EQUAL("rarytree"){ Q->adj=rarytree; goto param3; }
    if EQUAL("barbell"){ Q->adj=barbell; goto param3; }
    if EQUAL("planar"){ Q->adj=planar; goto param3; }
    if EQUAL("hyperbolic"){ Q->adj=hyperbolic; goto param3; }
    if EQUAL("kneser"){ Q->adj=kneser; goto param3; }
    if EQUAL("pat"){ Q->adj=pat; SETT.POS=1; goto param3; }
    if EQUAL("uno"){ Q->adj=uno; SETT.POS=1; goto param3; }
    if EQUAL("ngon"){ Q->adj=ngon; SETT.POS=1; goto param3; }
    if EQUAL("wpsl") { Q->adj=wpsl; SETT.POS=1; Q->param[3]=0; goto param3; }
    if EQUAL("wpsld"){ Q->adj=wpsl; SETT.POS=1; Q->param[3]=1; goto param3; }
    if EQUAL("upsl") { Q->adj=wpsl; SETT.POS=1; Q->param[3]=2; goto param3; }
    if EQUAL("upsld"){ Q->adj=wpsl; SETT.POS=1; Q->param[3]=3; goto param3; }
    if EQUAL("wdis") { Q->adj=wpsl; SETT.POS=1; Q->param[3]=4; goto param3; }
    if EQUAL("wdisd"){ Q->adj=wpsl; SETT.POS=1; Q->param[3]=5; goto param3; }
    if EQUAL("udis") { Q->adj=wpsl; SETT.POS=1; Q->param[3]=6; goto param3; }
    if EQUAL("udisd"){ Q->adj=wpsl; SETT.POS=1; Q->param[3]=7; goto param3; }
    //
    if EQUAL("chess"){ Q->adj=chess; goto param4; }

    /********************/
    /* graphes composés */
    /********************/

    if EQUAL("theta"){ i++;
        Q->adj=thetagone; SETT.POS=1;
        Q->param[0]=atoi(GetArgInc(&i));
        Q->param[1]=3;
        Q->param[2]=atoi(GetArgInc(&i));
        Q->param[2]=max(1,Q->param[2]);
        Q->dparam[0]=6.0/Q->param[2];
        goto fin;
      }
    if EQUAL("dtheta"){ i++;
        Q->adj=thetagone; SETT.POS=1;
        Q->param[0]=atoi(GetArgInc(&i));
        Q->param[1]=3;
        Q->param[2]=atoi(GetArgInc(&i))/2;
        Q->param[2]=max(1,Q->param[2]);
        Q->dparam[0]=3.0/Q->param[2];
        goto fin;
      }
    if EQUAL("yao"){ i++;
        Q->adj=thetagone; SETT.POS=1;
        Q->param[0]=atoi(GetArgInc(&i));
        Q->param[1]=0;
        Q->param[2]=atoi(GetArgInc(&i));
        Q->param[2]=max(1,Q->param[2]);
        Q->dparam[0]=2.0/Q->param[2];
        goto fin;
      }
    if EQUAL("path"){ i++;
        Q->adj=grid;
        Q->param[0]=1;
        Q->param[1]=atoi(GetArgInc(&i));
        goto fin;
      }
    if EQUAL("torus"){ i++;
        Q->adj=grid;
        Q->param[0]=2;
        Q->param[1]=-atoi(GetArgInc(&i));
        Q->param[2]=-atoi(GetArgInc(&i));
        goto fin;
    }
    if EQUAL("mesh"){ i++;
        Q->adj=grid;
        Q->param[0]=2;
        Q->param[1]=atoi(GetArgInc(&i));
        Q->param[2]=atoi(GetArgInc(&i));
        goto fin;
      }
    if EQUAL("mobius"){ i++;
        Q->adj=ring; // attention ! paramètres de type "grid"
        Q->param[0]=3;
        Q->param[1]=atoi(GetArgInc(&i));
        Q->param[2]=1;
        Q->param[3]=Q->param[1]/2;
        goto fin;
      }
    if EQUAL("ladder"){ i++;
        Q->adj=grid;
        Q->param[0]=Q->param[1]=2;
        Q->param[2]=atoi(GetArgInc(&i));
        goto fin;
      }
    if EQUAL("johnson"){ i++;
        Q->adj=kneser;
        Q->param[0]=atoi(GetArgInc(&i));
        Q->param[1]=atoi(GetArgInc(&i));
        Q->param[2]=Q->param[1]-2;
        Q->not=!Q->not;
        goto fin;
      }
    if EQUAL("odd"){ i++;
        Q->adj=kneser;
        int n=atoi(GetArgInc(&i));
        Q->param[0]=2*n-1;
        Q->param[1]=n-1;
        Q->param[2]=0;
        goto fin;
      }
    if EQUAL("star"){ i++;
        Q->adj=rpartite;
        Q->param[0]=2;
        Q->param[1]=1;
        Q->param[2]=atoi(GetArgInc(&i));
        goto fin;
      }
    if EQUAL("bipartite"){ i++;
        Q->adj=rpartite;
        Q->param[0]=2;
        Q->param[1]=atoi(GetArgInc(&i));
        Q->param[2]=atoi(GetArgInc(&i));
        goto fin;
      }
    if EQUAL("clique"){ i++;
        Q->adj=ring; // attention ! paramètres de type "grid"
        Q->not=!Q->not;
        Q->param[0]=1;
        Q->param[1]=atoi(GetArgInc(&i));
        goto fin;
      }
    if EQUAL("cycle"){ i++;
        Q->adj=ring; // attention ! paramètres de type "grid"
        Q->param[0]=2;
        Q->param[1]=atoi(GetArgInc(&i));
        Q->param[2]=1;
        goto fin;
      }
    if EQUAL("star-polygon"){ i++;
        Q->adj=ring; // attention ! paramètres de type "grid"
        SETT.POS=1;
        SETT.XYtype=XY_DISK;
        Q->param[0]=2;
        Q->param[1]=atoi(GetArgInc(&i));
        Q->param[2]=1;
        goto fin;
      }
    if EQUAL("convex-polygon"){ i++;
        Q->adj=ring; // attention ! paramètres de type "grid"
        SETT.POS=1;
        SETT.XYtype=XY_CONVEX;
        Q->param[0]=2;
        Q->param[1]=atoi(GetArgInc(&i));
        Q->param[2]=1;
        goto fin;
      }
    if(EQUAL("stable")||EQUAL("empty")){ i++;
      Q->adj=ring; // attention ! paramètres de type "grid"
      Q->param[0]=1;
      Q->param[1]=atoi(GetArgInc(&i));
      goto fin;
    }
    if EQUAL("point"){ i++;
        Q->adj=ring; // attention ! paramètres de type "grid"
        SETT.POS=1;
        Q->param[0]=1;
        Q->param[1]=atoi(GetArgInc(&i));
        goto fin;
      }
    if EQUAL("random"){ i++;
        Q->adj=ring; // attention ! paramètres de type "grid"
        Q->not=!Q->not;
        Q->param[0]=1;
        Q->param[1]=atoi(GetArgInc(&i));
        SETT.DELE=1-atof(GetArgInc(&i));
        goto fin;
      }
    if EQUAL("cylinder"){ i++;
        Q->adj=grid;
        Q->param[0]=2;
        Q->param[1]=atoi(GetArgInc(&i));
        Q->param[2]=-atoi(GetArgInc(&i));
        goto fin;
      }
    if EQUAL("caterpillar"){ i++;
        //Q->adj=grid;
        //k=atoi(GetArgInc(&i)); /* nb de sommets total */
        //STAR=randomu(k); /* entre 0...k-1 sommets de deg=1. Active l'opération star() */
        //Q->param[0]=1;
        //Q->param[1]=k-STAR; /* Q->param[0]=nb de sommets du chemin, qui est >=1 */
        Q->adj=NULL; // graphe désactivé
        goto fin;
      }
    if EQUAL("sunflower"){ i++;
        Q->adj=cage;
        Q->param[0]=3;
        Q->param[1]=2*atoi(GetArgInc(&i));
        Q->param[2]=2;
        Q->param[3]=0;
        goto fin;
      }
    if EQUAL("wheel"){ i++;
        Q->adj=ringarytree;
        Q->param[0]=1;
        Q->param[1]=0;
        Q->param[2]=atoi(GetArgInc(&i));
        Q->param[3]=2;
        goto fin;
      }
    if(EQUAL("tadpole")||EQUAL("dragon")){ i++;
      Q->adj=barbell;
      Q->param[0]=-atoi(GetArgInc(&i));
      Q->param[1]=1;
      Q->param[2]=atoi(GetArgInc(&i));
      goto fin;
    }
    if EQUAL("pan"){ i++;
        Q->adj=barbell;
        Q->param[0]=-atoi(GetArgInc(&i));
        Q->param[1]=1;
        Q->param[2]=1;
        goto fin;
      }
    if EQUAL("web"){ i++;
        Q->adj=ringarytree;
        Q->param[2]=atoi(GetArgInc(&i));
        Q->param[0]=atoi(GetArgInc(&i));
        Q->param[1]=1;
        Q->param[3]=2;
        goto fin;
      }
    if EQUAL("percolation"){ i++;
        Q->adj=udg; SETT.POS=1; SETT.XYtype=XY_MESH; SETT.ROUND=0;
        SETT.Xmesh=atoi(GetArgInc(&i));
        SETT.Ymesh=atoi(GetArgInc(&i));
        Q->param[0]=SETT.Xmesh*SETT.Ymesh; /* nombre de sommets */
        Q->dparam[0]=1; /* rayon */
        SETT.DELE=1-CheckProba(atof(GetArgInc(&i))); /* proba existence arête */
        SETT.NORM=NORM_L1;
        goto fin;
      }
    if EQUAL("hudg"){ i++; /* paramétrage à revoir */
        Q->adj=udg; SETT.POS=1;
        Q->param[0]=atoi(GetArgInc(&i));
        Q->dparam[0]=atof(GetArgInc(&i));
        SETT.XYtype=XY_HYPER;
        SETT.XYpower=Q->dparam[0];
        SETT.NORM=NORM_HYPER;
        goto fin;
      }
    if EQUAL("plrg"){ i++;
        Q->adj=bdrg;
        int *S=power_law_seq(atoi(GetArgInc(&i)),atof(GetArgInc(&i)),NULL);
        if(S==NULL) Erreur(6);
        // attention ! S pourrait être de taille < PARMAX
        if(S[0]+1<PARMAX) REALLOC(S,PARMAX);
        free(Q->param); Q->param=S;
        goto fin;
      }
    if EQUAL("cubic"){ i++;
        Q->adj=fdrg;
        Q->param[0]=2;
        Q->param[1]=atoi(GetArgInc(&i));
        Q->param[2]=3;
        goto fin;
      }
    if EQUAL("regular"){ i++;
        Q->adj=fdrg;
        Q->param[0]=2;
        Q->param[1]=atoi(GetArgInc(&i));
        Q->param[2]=atoi(GetArgInc(&i));
        goto fin;
      }
    if EQUAL("syracuse"){ i++;
        Q->adj=collatz;
        Q->directed=Q->loop=1;
        // attention ! paramètres de type "grid"
        Q->param[0]=5;
        Q->param[1]=atoi(GetArgInc(&i));
        Q->param[2]=1; Q->param[3]=0;
        Q->param[4]=3; Q->param[5]=1;
        goto fin;
      }
    if EQUAL("kakutami_3x+1"){ i++;
        Q->adj=collatz;
        Q->directed=Q->loop=1;
        // attention ! paramètres de type "grid"
        Q->param[0]=5;
        Q->param[1]=atoi(GetArgInc(&i));
        Q->param[2]=1; Q->param[3]=0;
        Q->param[4]=6; Q->param[5]=2;
        goto fin;
      }
    if EQUAL("kakutami_5x+1"){ i++;
        Q->adj=collatz;
        Q->directed=Q->loop=1;
        // attention ! paramètres de type "grid"
        Q->param[0]=13;
        Q->param[1]=atoi(GetArgInc(&i));
        //                                 mod6  relation
        Q->param[ 2]= 3; Q->param[3]= 0; //  0    div2
        Q->param[ 4]=30; Q->param[5]= 6; //  1    5x+1
        Q->param[ 6]= 3; Q->param[7]= 0; //  2    div2
        Q->param[ 8]= 2; Q->param[9]= 0; //  3    div3
        Q->param[10]= 3; Q->param[11]=0; //  4    div2
        Q->param[12]=30; Q->param[13]=6; //  5    5x+1
        goto fin;
      }
    if EQUAL("kakutami_7x+1"){ i++;
        Q->adj=collatz;
        Q->directed=Q->loop=1;
        // attention ! paramètres de type "grid"
        Q->param[0]=61;
        Q->param[1]=atoi(GetArgInc(&i));
        //                                   mod30  relation
        Q->param[ 2]= 15; Q->param[3]=  0; //  0     div2
        Q->param[ 4]=210; Q->param[5]= 30; //  1     7x+1
        Q->param[ 6]= 15; Q->param[7]=  0; //  2     div2
        Q->param[ 8]= 10; Q->param[9]=  0; //  3     div3
        Q->param[10]= 15; Q->param[11]= 0; //  4     div2
        Q->param[12]=  6; Q->param[13]= 0; //  5     div5
        Q->param[14]= 15; Q->param[15]= 0; //  6     div2
        Q->param[16]=210; Q->param[17]=30; //  7     7x+1
        Q->param[18]= 15; Q->param[19]= 0; //  8     div2
        Q->param[20]= 10; Q->param[21]= 0; //  9     div3
        Q->param[22]= 15; Q->param[23]= 0; // 10     div2
        Q->param[24]=210; Q->param[25]=30; // 11     7x+1
        Q->param[26]= 15; Q->param[27]= 0; // 12     div2
        Q->param[28]=210; Q->param[29]=30; // 13     7x+1
        Q->param[30]= 15; Q->param[31]= 0; // 14     div2
        Q->param[32]= 10; Q->param[33]= 0; // 15     div3
        Q->param[34]= 15; Q->param[35]= 0; // 16     div2
        Q->param[36]=210; Q->param[37]=30; // 17     7x+1
        Q->param[38]= 15; Q->param[39]= 0; // 18     div2
        Q->param[40]=210; Q->param[41]=30; // 19     7x+1
        Q->param[42]= 15; Q->param[43]= 0; // 20     div2
        Q->param[44]= 10; Q->param[45]= 0; // 21     div3
        Q->param[46]= 15; Q->param[47]= 0; // 22     div2
        Q->param[48]=210; Q->param[49]=30; // 23     7x+1
        Q->param[50]= 15; Q->param[51]= 0; // 24     div2
        Q->param[52]=  6; Q->param[53]= 0; // 25     div5
        Q->param[54]= 15; Q->param[55]= 0; // 26     div2
        Q->param[56]= 10; Q->param[57]= 0; // 27     div3
        Q->param[58]= 15; Q->param[59]= 0; // 28     div2
        Q->param[60]=210; Q->param[61]=30; // 29     7x+1
        goto fin;
      }
    if EQUAL("farkas"){ i++;
        Q->adj=collatz;
        Q->directed=Q->loop=1;
        // attention ! paramètres de type "grid"
        Q->param[0]=25;
        Q->param[1]=atoi(GetArgInc(&i));
        //                                 mod12 relation
        Q->param[ 2]= 6; Q->param[3]= 0; //  0    div2
        Q->param[ 4]= 6; Q->param[5]= 6; //  1    (x+1)/2
        Q->param[ 6]= 6; Q->param[7]= 0; //  2    div2
        Q->param[ 8]= 4; Q->param[9]= 0; //  3    div3
        Q->param[10]= 6; Q->param[11]=0; //  4    div2
        Q->param[12]= 6; Q->param[13]=6; //  5    (x+1)/2
        Q->param[14]= 6; Q->param[15]=0; //  6    div2
        Q->param[16]=18; Q->param[17]=6; //  7    (3x+1)/2
        Q->param[18]= 6; Q->param[19]=0; //  8    div2
        Q->param[20]= 4; Q->param[21]=0; //  9    div3
        Q->param[22]= 6; Q->param[23]=0; // 10    div2
        Q->param[24]=18; Q->param[25]=6; // 11    (3x+1)/2
        goto fin;
      }

    /* graphes composés avec type de paramètres déjà rencontrés */

    if EQUAL("tree"){ Q->adj=arboricity; Q->param[1]=1; goto param1; }
    if EQUAL("rbinary"){ Q->adj=rarytree; Q->param[1]=2; Q->param[2]=0; goto param1; }
    if EQUAL("rbinaryz"){ Q->adj=rarytree; Q->param[1]=2; Q->param[2]=1; goto param1; }
    if EQUAL("outerplanar"){ Q->adj=kpage; Q->param[1]=1; goto param1; }
    if EQUAL("squaregraph"){ Q->adj=planar; Q->param[1]=Q->param[2]=4; goto param1; }
    if EQUAL("prism"){ Q->adj=gpetersen; Q->param[1]=1; goto param1; }
    if EQUAL("d-octahedron"){ Q->adj=matching; Q->not=!Q->not; goto param1; }
    if EQUAL("nng"){ Q->adj=knng; Q->param[1]=1; SETT.POS=1; goto param1; }
    if EQUAL("biggs-smith"){ Q->adj=biggs; Q->param[1]=17; goto param1; }
    if EQUAL("binary"){ Q->adj=ringarytree;
        Q->param[1]=Q->param[2]=2;Q->param[3]=0; goto param1; }
    if EQUAL("td-delaunay"){ Q->adj=thetagone;
        SETT.POS=1; Q->param[1]=Q->param[2]=3; Q->dparam[0]=1; goto param1; }
    //
    if EQUAL("kpath"){ Q->adj=ktree; Q->param[2]=1; goto param2; }
    if EQUAL("kstar"){ Q->adj=ktree; Q->param[2]=2; goto param2; }
    if EQUAL("tw"){ Q->adj=ktree; Q->param[2]=0; SETT.DELE=.5; goto param2; }
    if EQUAL("pw"){ Q->adj=ktree; Q->param[2]=1; SETT.DELE=.5; goto param2; }
    if EQUAL("knight"){ Q->adj=chess; Q->param[2]=1;Q->param[3]=2; goto param2; }
    if EQUAL("camel"){ Q->adj=chess; Q->param[2]=1;Q->param[3]=3; goto param2; }
    if EQUAL("giraffe"){ Q->adj=chess; Q->param[2]=1;Q->param[3]=4; goto param2; }
    if EQUAL("zebra"){ Q->adj=chess; Q->param[2]=2;Q->param[3]=3; goto param2; }
    if EQUAL("antelope"){ Q->adj=chess; Q->param[2]=2;Q->param[3]=4; goto param2; }
    if EQUAL("lollipop"){ Q->adj=barbell; Q->param[2]=0; goto param2; }
    //
    if EQUAL("arytree"){ Q->adj=ringarytree; Q->param[3]=0; goto param3; }

    /* graphes sans paramètres mais composés d'un graphe de base
       contenant des paramètres, on doit donc passer par CheckHelp()
       avec goto param0; */

    // 1 paramètre
    if(EQUAL("cube")||EQUAL("hexahedron")){ Q->adj=crown; Q->param[0]=4; goto param0; }
    if EQUAL("octahedron"){ Q->adj=antiprism; Q->param[0]=3; goto param0; }
    if EQUAL("dodecahedron"){ Q->adj=gpetersen; Q->param[0]=10; Q->param[1]=2; goto param0; }
    if EQUAL("associahedron"){ Q->adj=flip; Q->param[0]=6; goto param0; }
    if EQUAL("tietze"){ Q->adj=flower_snark; Q->param[0]=3; goto param0; }
    if EQUAL("grotzsch"){ Q->adj=mycielski; Q->param[0]=4; goto param0; }
    if EQUAL("egraph"){ Q->adj=comb; Q->param[0]=3; goto param0; }
    if EQUAL("parapluie"){ Q->adj=parachute; Q->not=!Q->not; goto param0; }
    // 2 paramètres
    if EQUAL("nauru"){ Q->adj=pstar; Q->param[0]=4;Q->param[1]=2; goto param0; }
    if EQUAL("hajos"){ Q->adj=sierpinski; Q->param[0]=2;Q->param[1]=3; goto param0; }
    if EQUAL("netgraph"){ Q->adj=sierpinski;Q->not=!Q->not;Q->param[0]=2;Q->param[1]=3; goto param0; }
    if EQUAL("house"){ Q->adj=grid; Q->not=!Q->not; Q->param[0]=1;Q->param[1]=5; goto param0; }
    if EQUAL("tetrahedron"){ Q->adj=ring; Q->not=!Q->not; Q->param[0]=4; Q->param[1]=0; goto param0; }
    if EQUAL("claw"){ Q->adj=rpartite; Q->param[0]=2;Q->param[1]=1;Q->param[2]=3; goto param0; }
    if EQUAL("desargues"){ Q->adj=gpetersen; Q->param[0]=10;Q->param[1]=3; goto param0; }
    if EQUAL("durer"){ Q->adj=gpetersen; Q->param[0]=6;Q->param[1]=2; goto param0; }
    if EQUAL("mobius-kantor"){ Q->adj=gpetersen; Q->param[0]=8;Q->param[1]=3; goto param0; }
    if EQUAL("gem"){ Q->adj=fan; Q->param[0]=4;Q->param[1]=1; goto param0; }
    if EQUAL("diamond"){ Q->adj=fan; Q->param[0]=Q->param[1]=2; goto param0; }
    if EQUAL("cross"){ Q->adj=banana; Q->param[0]=1; Q->param[1]=4; goto param0; }
    if(EQUAL("tgraph")||EQUAL("fork")){ Q->adj=banana;Q->param[0]=1;Q->param[1]=3; goto param0; }
    if EQUAL("ygraph"){ Q->adj=banana; Q->param[0]=3;Q->param[1]=1; goto param0; }
    if EQUAL("cuboctahedron"){ Q->adj=linial; Q->param[0]=4;Q->param[1]=2; goto param0; }
    // 3 paramètres
    if EQUAL("petersen"){ Q->adj=kneser; Q->param[0]=5;Q->param[1]=2;Q->param[2]=0; goto param0; }
    if EQUAL("banner"){ Q->adj=barbell; Q->param[0]=-4;Q->param[1]=1;Q->param[2]=1; goto param0; }
    if EQUAL("paw"){ Q->adj=barbell; Q->param[0]=-3;Q->param[1]=1;Q->param[2]=1; goto param0; }
    if EQUAL("theta0"){ Q->adj=barbell; Q->param[0]=Q->param[1]=-5;Q->param[2]=-2; goto param0; }
    if EQUAL("utility"){ Q->adj=rpartite; Q->param[0]=2;Q->param[1]=Q->param[2]=3; goto param0; }
    if EQUAL("domino"){ Q->adj=grid; Q->param[0]=Q->param[1]=2;Q->param[2]=3; goto param0; }
    if EQUAL("kite"){ Q->adj=banana; Q->not=!Q->not;Q->param[0]=1;Q->param[1]=3; goto param0; }
    if EQUAL("hourglass"){ Q->adj=barbell; Q->param[0]=Q->param[1]=3;Q->param[2]=0; goto param0; }
    // 4 paramètres
    if EQUAL("wagner"){ Q->adj=ring;
        Q->param[0]=3;
        Q->param[1]=8;
        Q->param[2]=1; Q->param[3]=4;
        goto param0;
      }
    if EQUAL("heawood"){ Q->adj=cage;
        Q->param[0]=3;
        Q->param[1]=14;
        Q->param[2]=5; Q->param[3]=-5;
        goto param0;
      }
    if EQUAL("franklin"){ Q->adj=cage;
        Q->param[0]=3;
        Q->param[1]=12;
        Q->param[2]=5; Q->param[3]=-5;
        goto param0;
      }
    // 5 paramètres
    if EQUAL("mcgee"){ Q->adj=cage;
        Q->param[0]=4;
        Q->param[1]=24;
        Q->param[2]=12; Q->param[3]=7; Q->param[4]=-7;
        goto param0;
      }
    if EQUAL("bidiakis"){ Q->adj=cage;
        Q->param[0]=4;
        Q->param[1]=12;
        Q->param[2]=-4; Q->param[3]=6; Q->param[4]=4;
        goto param0;
      }
    // 6 paramètres
    if EQUAL("dyck"){ Q->adj=cage;
        Q->param[0]=5;
        Q->param[1]=32;
        Q->param[2]=5; Q->param[3]=0; Q->param[4]=13; Q->param[5]=-13;
        goto param0;
      }
    if EQUAL("gosset"){ Q->adj=ggosset;
        Q->param[0]=5;
        Q->param[1]=8;
        Q->param[2]=2; Q->param[3]=3; Q->param[4]=6; Q->param[5]=-1;
        goto param0;
      }
    // 8 paramètres
    if EQUAL("pappus"){ Q->adj=cage;
        Q->param[0]=7;
        Q->param[1]=18;
        Q->param[2]=5; Q->param[3]=7; Q->param[4]=-7;
        Q->param[5]=7; Q->param[6]=-7; Q->param[7]=-5;
        goto param0;
      }
    if EQUAL("tutte-coexter"){ Q->adj=cage;
        Q->param[0]=7;
        Q->param[1]=30;
        Q->param[2]=-7; Q->param[3]=9; Q->param[4]=13;
        Q->param[5]=-13; Q->param[6]=-9; Q->param[7]=7;
        goto param0;
      }
    if EQUAL("gray"){ Q->adj=cage;
        Q->param[0]=7;
        Q->param[1]=54;
        Q->param[2]=7; Q->param[3]=-7;
        Q->param[4]=25; Q->param[5]=-25; Q->param[6]=13; Q->param[7]=-13;
        goto param0;
      }
    // 14 paramètres
    if EQUAL("chvatal"){ Q->adj=cage;
        Q->param[0]=13;
        Q->param[1]=12;
        Q->param[2]=Q->param[4]=Q->param[7]=Q->param[10]=Q->param[12]=Q->param[13]=3;
        Q->param[3]=Q->param[5]=Q->param[6]=Q->param[8]=6;
        Q->param[9]=Q->param[11]=-3;
        goto param0;
      }

  fin:
    if(j==i){
      if PREFIX("-") Erreur(2); /* option non trouvée */
      Erreur(10); /* graphe non trouvé */
    }

  } /* fin du while(i<ARGC) ... */

  if((Q->adj==NULL)&&(SETT.FAMILY==NULL)) Erreur(10); // graphe non trouvé
  if(SETT.FAMILY) goto check; // cas d'une option -filter, on saute à la fin

  /* options qui ne vont pas ensemble */

  if((SETT.LOADC)&&(SETT.PERMUTE||Q->not)) Erreur(29); // options incompatibles
  if((SETT.LOADC)&&(SETT.CHECK<=CHECK_ON)) Erreur(30); // manque -check


  /***********************************

           COEUR DU GENERATEUR

  ***********************************/

  /* initialisation du graphe, calcule Q->n avant la suppression
     éventuelle de sommets, lit le graphe Q->G si adj=load, détermine
     (Q->xpos,Q->ypos) si graphe géométrique */

  Q->code=QUERY_INIT; Q->seed=SETT.SEED; // seed au moment de l'initialisation du graphe
  if(Q->adj(Q)&&(Q->error)) Erreur(Q->error); // exécute l'init, vérifie code erreur
  if(Q->n<0) Q->n=0; // ne devrait jamais arriver

  if(SETT.LOADC){ SETT.GF=Q->G; GRAPH.NF=Q->n; Q->adj=NULL; goto check; } // saute la génération d'arêtes
  if(SETT.POS && Q->xpos==NULL) InitXY(Q); // il faut déterminer les positions (si pas déjà fait)
  if(abs(SETT.LABEL)==1) SETT.PERMUTE=0; // si on souhaite les labels d'origine, on ne permute rien

  ALLOC(GRAPH.V,Q->n);       // GRAPH.V[i]=étiquette du sommet i, -1 si i est supprimé
  ALLOC(GRAPH.VF,Q->n);      // GRAPH.VF[j]=indice du j-ème sommet non supprimé
  GRAPH.NF=InitVertex(Q->n,SETT.DELV); // initialise GRAPH.V[i], GRAPH.VF[i] et renvoie GRAPH.NF=#sommets final
  ALLOC(GRAPH.INC,Q->n);     // GRAPH.INC[i]=1 ssi i possède un voisin, 0 si sommet isolé
  for(j=0;j<GRAPH.NF;j++) GRAPH.INC[GRAPH.VF[j]]=0; // au départ que des sommets isolés (=deg 0)

  /* constantes pour accélérer les tests de la boucle principale */
  long const seuil_edge=(1.0-SETT.DELE)*RAND_MAX; // dans [0,RAND_MAX]
  long const seuil_redirect=(double)(SETT.REDIRECT)*RAND_MAX; // dans [0,RAND_MAX]

  /*
    Génère les adjacences i-j en tenant compte des sommets isolés et
    des sommets supprimés. Les sommets isolés sont affichés en dernier
    à cause de l'option -redirect. On a toujours i<j lorsque l'arête
    i-j doit être sortie et que Q->directed=0. Si on a SETT.FAST=1, alors
    on génère le graphe à partir de Q->G, s'il existe ou si on peut le
    générer rapidement.
  */

  /* initialise le format d'affichage */
  Q->code=QUERY_INIT; Out(Q);

  if(SETT.FAST){ // si -fast et Q->G ou QUERY_GRAPH existe

    if(Q->G==NULL){ // si Q->G n'existe pas
      Q->code=QUERY_GRAPH; // essaye de génèrer le graphe
      if(Q->adj(Q) || Q->G==NULL) Erreur(25); // pb: -fast sans fonction QUERY_GRAPH
    }// ici Q->G existe

    /* ne teste que les arêtes de Q->G en O(m+n) */

    int const redirect=(SETT.REDIRECT!=0);

    for(i=0;i<Q->n;i++) // pour tous les sommets
      if(GRAPH.V[i]>=0)       // si le sommet i existe
        for(int t=0,d=Q->G->d[i];t<d;t++){
          j=Q->G->L[i][t]; if((Q->G->sym)&&(j<i)) continue; // il faut i<j si Q->G symétrique
          if((GRAPH.V[j]>=0)&&((!Q->directed)||(i!=j)||(Q->loop))) // si j existe ...
            if(random()<=seuil_edge){
              if(redirect){ // si redirection
                j=(random()<=seuil_redirect)? randomu(Q->n) : j;
                if((GRAPH.V[j]<0)||(j==i)) continue; // prochain voisin
              }
              GRAPH.INC[i]++; // un voisin de plus pour i
              GRAPH.INC[j]++; // un voisin de plus pour j
              Q->code=QUERY_ADJ; Q->i=i,Q->j=j;
              Out(Q); // sort l'arête i-j avec i<j
            }
        }
  }else{

    /* teste et affiche les O(n^2) arcs ou arêtes possibles */

    int const noredirect=(SETT.REDIRECT==0);

    for(i=0;i<Q->n;i++)    // pour tous les sommets
      if(GRAPH.V[i]>=0){         // si le sommet i existe
        for(j=(Q->directed)?0:i+(Q->loop==0);j<Q->n;j++) // pour tous les j>i
          if((GRAPH.V[j]>=0)&&((!Q->directed)||(i!=j)||(Q->loop))) // si j existe ...
            if(random()<=seuil_edge){
              Q->code=QUERY_ADJ; Q->i=i,Q->j=j; Q->adj(Q);
              Q->a |= (Q->loop==2)&&(i==j); // si boucle forcée
              if((Q->a)^(Q->not)){
                /* ici l'arête i-j devrait être sortie */
                if(noredirect){ // si pas de redirection d'arête
                  GRAPH.INC[i]++; // un voisin de plus pour i
                  GRAPH.INC[j]++; // un voisin de plus pour j
                  Q->i=i,Q->j=j; // ici Q->code=QUERY_ADJ
                  Out(Q); // sort l'arête i-j
                }else{ // on redirige l'arête i-j vers i-k
                  k=(random()<=seuil_redirect)? randomu(Q->n) : j;
                  if((GRAPH.V[k]>=0)&&(k!=i)){
                    /* on affiche l'arête que si k existe et si k<>i.
                       Attention ! il ne faut toucher ni à i ni à j */
                    GRAPH.INC[i]++; // un voisin de plus pour i
                    GRAPH.INC[k]++; // un voisin de plus pour k
                    if(k<i){
                      Q->i=k,Q->j=i; // ici Q->code=QUERY_ADJ
                      Out(Q);
                    }else{
                      Q->i=i,Q->j=k; // ici Q->code=QUERY_ADJ
                      Out(Q); // pour avoir i<j
                    }
                  }
                }
              }
            }
      }

  }

  /* affiche les sommets isolés */
  for(Q->i=0;Q->i<Q->n;Q->i++)
    if((GRAPH.V[Q->i]>=0)&&(!GRAPH.INC[Q->i])){ Q->code=QUERY_ISOL; Out(Q); }

  /* fin de l'affichage, doit être fait avant adj() avec QUERY_END */
  Q->code=QUERY_END; Out(Q); /* NB: calcule SETT.GF si SETT.CHECK */

  if((SETT.CHECK)&&(SETT.POS)){ // mémorise Q->xpos,Q->ypos qui vont être supprimés par adj() avec QUERY_END
    ALLOCZ(SETT.GF->xpos,GRAPH.NF,Q->xpos[GRAPH.VF[_i]]);
    ALLOCZ(SETT.GF->ypos,GRAPH.NF,Q->ypos[GRAPH.VF[_i]]);
  }

  free(GRAPH.V);
  free(GRAPH.VF);
  free(GRAPH.INC);

 /* termine la fonction Q->adj() */
  Q->code=QUERY_END;
  Q->adj(Q);
  Q->adj=NULL;

  /***********************************

           FIN DU GENERATEUR

         Si on a SETT.CHECK<>0 alors:
         - le graphe généré est SETT.GF
         - son nombre de sommets est GRAPH.NF

  ***********************************/

 check:
  /* NB: dans le cas SETT.LOADC on ne fait pas adj(Q) avec QUERY_END,
     c'est-à-dire load(Q) car sinon load(Q) va libèrer le graphe
     Q->G. Or on veut conserver SETT.GF=Q->G précisément. */

  if(SETT.CHECK){
    if((SETT.GF==NULL)||(SETT.GF->n!=GRAPH.NF)) Erreur(32); /* ne devrait jamais arriver */

    switch(SETT.CHECK){

    case CHECK_MAINCC:{
      param_dfs *p=dfs(SETT.GF,MEM(CPARAM,0,int),NULL);
      int d0,d1,n,c;
      for(i=c=n=d0=d1=0;i<p->nc;i++){ /* détermine c=la plus grosse cc */
        /* d1-d0=nb de sommets de la cc numéro i */
        d1=(i+1<p->nc)? p->d[p->R[i+1]] : GRAPH.NF;
        if(d1-d0>n){ n=d1-d0; c=i; } /* n=nb de sommets de cc max */
        d0=d1;
      }
      c=p->C[p->R[c]]; /* c=couleur de la composante max */
      NALLOC(int,T,n); /* T=sommet de SETT.GF à garder */
      for(i=j=0;i<GRAPH.NF;i++) if(p->C[i]==c) T[j++]=i;
      free_param_dfs(p); /* p ne sert plus à rien */
      graph* C=ExtractSubgraph(SETT.GF,T,n,1); /* construit la cc max */
      free(T); /* T ne sert plus à rien */
      SETT.CHECK=CHECK_OFF; /* pour ne pas restocker le graphe */
      PrintGraph(C);
      free_graph(C);
    }break;

    case CHECK_SUBDIV:{
      int n=MEM(CPARAM,0,int);
      if(n<0) n=-n*nb_edges(SETT.GF);
      graph* C=subdivision(SETT.GF,n,SETT.VARIANT); // SETT.VARIANT=0 par défaut
      SETT.CHECK=CHECK_OFF; /* pour ne pas restocker le graphe */
      PrintGraph(C);
      free_graph(C);
    }break;

    case CHECK_BFS:{
      param_bfs *p=bfs(SETT.GF,MEM(CPARAM,0,int),NULL);
      int t,c;
      printf("root=%i\n",p->root);
      printf("rad[%i]=%i\n",p->root,p->radius);
      printf("cycle[%i]=%i%s\n",p->root,p->cycle,(p->cycle<0)?" (undefined)":"");
      printf("#vertices traversed=%i\n",p->n);
      printf("distance:\n");
      for(k=0;k<=p->radius;k++){
        printf(" d=%i:",k);
        for(c=t=0;t<GRAPH.NF;t++) if(p->D[t]==k){ c++; printf(" %i",t); }
        printf("  (×%i)\n",c);
      }
      printf("vertices not connected to the source:");
      for(t=c=0;t<GRAPH.NF;t++) if(p->D[t]<0) printf(" %i",t), c++;
      if(c==0) printf(" none\n");
      else printf("  (×%i)\n",c);
      printf("parent:");
      for(k=0;k<GRAPH.NF;k++) printf(" %i",p->P[k]);
      printf("\n");
      free_param_bfs(p);
    }break;

    case CHECK_DFS:
    case CHECK_NCC:{
      if(GRAPH.NF<=0) printf("Empty graph\n");
      int m,s=(SETT.CHECK==CHECK_DFS)? MEM(CPARAM,0,int) : 0;
      if(SETT.CHECK==CHECK_DFS) printf("source: %i\n",s);
      param_dfs *p=dfs(SETT.GF,s,NULL);
      printf("#component: %i%s\n",p->nc,(p->nc==1)?" (connected)":"");
      printf("#cut-vertex: %i%s\n",p->na,
             ((p->nc==1)&&(p->na==0)&&(GRAPH.NF>2))?" (biconnected)":"");
      if(p->nc>1) PrintDistribution(p->C,GRAPH.NF,-2,"- composant");
      if(SETT.CHECK==CHECK_NCC) goto check_ncc;

      printf("root:");
      for(i=0;i<p->nc;i++) printf(" %i",p->R[i]);
      if(p->na) printf("\ncut-vertex:");
      for(i=0;i<GRAPH.NF;i++) if(p->A[i]) printf(" %i",i);
      if(p->nc>1){
        printf("\ncomponent:");
        for(i=0;i<GRAPH.NF;i++) printf(" %i",p->C[i]);
      }

      printf("\nparent:");
      for(i=m=0;i<GRAPH.NF;i++){
        if(p->P[i]<0) printf(" -");
        else printf(" %i",p->P[i]);
        m=max(m,p->H[i]); // max depth
      }

      printf("\ndepth: %i",m);
      if(m==GRAPH.NF-1) printf(" (hamiltonian path!)");
      PRINTN;
      PrintDistribution(p->H,GRAPH.NF,-2,"- depth");

      /*
      // détail des hauteurs
      int h,c;
      for(h=0;h<=m;h++){
        printf(" h=%i:",h);
        for(i=c=0;i<GRAPH.NF;i++) if(p->H[i]==h) printf(" %i",i), c++;
        printf("  (×%i)\n",c);
      }
      */

    check_ncc:
      free_param_dfs(p);
    }break;

    case CHECK_BELLMAN:{
      if(!InitWeights(SETT.GF,IWPOS)) Erreur(6);
      int u;
      double dk,sk,d,t,s=0;
      param_bellman *p=Bellman_Ford(SETT.GF,MEM(CPARAM,0,int),NULL);
      printf("source=%i\n",p->source);
      for(k=0;k<GRAPH.NF;k++){
        if(p->dist[k]==DBL_MAX) p->dist[k]=INFINITY; // p->dist[k]=inf
        printf("dist[%i]=%lf \tparent=%i",k,p->dist[k],p->parent[k]);
        if(SETT.POS){ // compare à distance euclienne si graphe géométrique
          dk=hypot(SETT.GF->xpos[p->source]-SETT.GF->xpos[k],SETT.GF->ypos[p->source]-SETT.GF->ypos[k]);
          sk=(dk==0)? 1 : p->dist[k]/dk;
          if(sk>s) s=sk,u=k,d=dk; // vrai une fois car s=0 au départ
          printf(" \tstretch=%lf (=%lf/%lf)",sk,dk,p->dist[k]);
        }
        printf("\n");
      }
      t=p->dist[u]; // ici stretch s = s(k->u) = d/t
      if(SETT.POS){ // compare à distance euclienne si graphe géométrique
        printf("maximum stretch: %lf",s);
        if(d==0) printf("\n"); else printf(" (=%lf/%lf)\n",t,d);
        printf("maximum stretch pair: %i->%i\n",u,p->source);
        printf("maximum stretch path: %i",u);
        u=p->parent[u];
        while(u>=0){
          printf("->%i",u);
          u=p->parent[u];
        }
      }
      printf("\n");
      free_param_bellman(p);
    }break;

    case CHECK_STRETCH:
      /* Les appels multiples à Bellman-Ford sont optimisés et
         nécessitent que les distances soient symétriques ce qui est
         le cas des graphes géométriques. Notamment, on calcule un DFS
         de façon à minimiser les distances entre le sommet visité au
         temps t et t+1. Le gain est d'environ 20% pour un graphe
         géométrique à n=2000. TODO: Il faudrait plutôt faire un
         premier BFS puis de transformer parent[] en un tableau
         order[] de visite grâce à MakeTree().

         Pour trouver un exemple de graphe (géométrique aléatoire) à n
         sommet dont le stretch maximum dépasse sm, on peut faire:

         n=20; sm=1.97; s=0; i=0; while [[ $(echo "$s <= $sm" | bc) -eq 1 ]]; do s=$(./gengraph dtheta $n 6 -format no -seed $i -check stretch | grep -e "maximum stretch:" | awk '{print $3}'); echo "n=$n, stretch=$s, seed=$i"; i=$((i+1)); done

      */
      if(!InitWeights(SETT.GF,IW_GEO)) Erreur(44);
      else{
        //TopChrono(0);
        int u,v,w,a,b,x,um,vm,z;
        double sv,sw,dw,dv,tv,t,d,s=0;
        double dm,tm,sm=-1;
        NALLOC(int,T,GRAPH.NF+1); // T[0..]=chemin du stretch_max (se termine par -1)
        NALLOC(int,C,GRAPH.NF+1); // C[0..]=chemin du stretch_max min (se termine par -1)
        param_bellman *p=new_param_bellman(GRAPH.NF); p->multiple=1; // pour appels multiples

        // pour le DFS
        param_dfs *q=dfs(SETT.GF,0,NULL); // DFS dans G depuis 0
        NALLOC(int,order,GRAPH.NF);
        for(u=0;u<GRAPH.NF;u++) order[q->d[u]]=u; // order[t]=u ssi dfs[u]=t
        free_param_dfs(q);

        for(z=0;z<GRAPH.NF;z++){ // pour tous les sommets dans l'ordre DFS
          v=order[z]; // pour toutes les sources v
          Bellman_Ford(SETT.GF,v,p);
          sv=0; // sv=stretch max pour la source v
          for(w=0;w<GRAPH.NF;w++){
            dw=hypot(SETT.GF->xpos[v]-SETT.GF->xpos[w],SETT.GF->ypos[v]-SETT.GF->ypos[w]);
            if(p->dist[w]==DBL_MAX) p->dist[w]=INFINITY; // p->dist[w]=inf
            sw=(dw==0)? 1 : p->dist[w]/dw; // sw=stretch(w,v)
            if(sw>sv) sv=sw,u=w,dv=dw; // vrai une fois car sv=0 au départ
          }
          tv=p->dist[u]; // ici stretch_max pour v: sv = sv(v->u) = dv/tv
          if(sv>s){ // on a trouvé un stretch supérieur -> recopie dans T
            s=sv,a=u,b=v,d=dv,t=tv; // ici s = s(a,b) = d/t
            T[w=0]=x=u; while(x>=0) T[++w]=x=p->parent[x]; // termine par -1
          }
          if((sm<0)||(sv<sm)){ // stretch_max minimum
            sm=sv,um=u,vm=v,dm=dv,tm=tv; // sm = sm(um->vm) = dm/tm
            C[w=0]=x=u; while(x>=0) C[++w]=x=p->parent[x]; // termine par -1
          }
        }
        free(order);
        //printf("%s\n",TopChrono(0));
        free_param_bellman(p);

        printf("maximum stretch: %lf",s);
        if(GRAPH.NF==0){ printf(" (empty graph)\n"); free(T); free(C); break; }
        if(d==0) printf("\n"); else printf(" (=%lf/%lf)\n",t,d);
        printf("maximum stretch pair: %i->%i\n",a,b);
        printf("maximum stretch path: %i",T[w=0]);
        while(T[++w]>=0) printf("->%i",T[w]);
        printf("\n");
        free(T);

        printf("minimum max. stretch: %lf",sm);
        if(dm==0) printf("\n"); else printf(" (=%lf/%lf)\n",tm,dm);
        printf("minimum max. stretch pair: %i->%i\n",um,vm);
        printf("minimum max. stretch path: %i",C[w=0]);
        while(C[++w]>=0) printf("->%i",C[w]);
        printf("\n");
        free(C);
      }
      break;

    case CHECK_DEG:
      printf("#edges: %i\n",nb_edges(SETT.GF));
      PrintDistribution(SETT.GF->d,GRAPH.NF,-1,"- degree");
      break;

    case CHECK_DEGENERATE:{
      int *T=Prune(SETT.GF,&k,0);
      printf("Degenerate: %i\n",k);
      for(k=0;k<GRAPH.NF;k++) printf("%i ",T[k]);
      printf("\n");
      free(T);
    }break;

    case CHECK_PRUNE:{
      k=MEM(CPARAM,0,int);
      int *T=Prune(SETT.GF,&k,1); // T[0..k[ = liste des sommets à supprimer
      graph *S=ExtractSubgraph(SETT.GF,T,k,0);
      PrintGraph(S); // affiche le sous-graphe
      free_graph(S);
      free(T);
    }break;

    case CHECK_GCOLOR:{
      int *T=Prune(SETT.GF,NULL,0);
      int *C=GreedyColor(SETT.GF,T);
      printf("#colors: %i\n",1+SETT.GF->int1);
      PrintMorphism("Coloring (node->color):\n",C,SETT.GF->n);
      free(C);
      free(T);
    }break;

    case CHECK_KCOLOR:{
      int k=MEM(CPARAM,0,int);
      int *C=kColor(SETT.GF,k);
      if(C==NULL) printf("There is no %i-coloration for this graph.\n",k);
      else{
        printf("#colors: %i\n",1+SETT.GF->int1);
        PrintMorphism("Coloring (node->color):\n",C,SETT.GF->n);
        free(C);
      }
    }break;

    case CHECK_KCOLORSAT:
      kColorSat(SETT.GF,MEM(CPARAM,0,int));
      break;

    case CHECK_KINDEPSAT:
      kIndepSat(SETT.GF,MEM(CPARAM,0,int));
      break;

    case CHECK_PS1:  k=0; goto check_ps;
    case CHECK_PS1b: k=1; goto check_ps;
    case CHECK_PS1c: k=2; goto check_ps;
    case CHECK_PS1x: k=3;
    check_ps:;
      path *P=new_path(SETT.GF,NULL,GRAPH.NF);
      int v=PS1(SETT.GF,P,k);
      printf("#tests: %i\nPS1: %s\n",SETT.GF->int1,v?"yes (PS1 for sure)":"no (probably not PS1)");
      free_path(P);
      break;

    case CHECK_TWDEG:{
      int *T=Prune(SETT.GF,&k,0);
      printf("treewidth <= %i\n",Treewidth(SETT.GF,0));
      printf("treewidth >= %i\n",k);
      free(T);
    }break;

    case CHECK_TW:
      k=Treewidth(SETT.GF,1);
      printf("#tests: %i\ntreewidth: %i\n",SETT.GF->int1,k);
      break;

    case CHECK_DIAMETER:{
      param_bfs *p;
      int u,x=-1;
      for(u=0;u<GRAPH.NF;u++){
        p=bfs(SETT.GF,u,NULL);
        if(p->n<GRAPH.NF) break; /* non connexe */
        x=max(x,p->radius);
      }
      free_param_bfs(p);
      printf("diameter: ");
      if(x<0) printf("%s","+∞");
      else printf("%i",x);
      printf("\n");
    }break;

    case CHECK_VOLM:{
      // on supprime tous les arcs décroissant
      // on aurait pu ensuite faire un simple DFS
      param_bellman *p=new_param_bellman(GRAPH.NF);
      if(!InitWeights(SETT.GF,IWPOS)) Erreur(6);
      HalfGraph(SETT.GF,1); // u->v avec u<v, attention! SETT.GF est modifié
      NALLOC(int,M,GRAPH.NF); // M[u]=volume monotone de u
      int u,v;
      for(u=0;u<GRAPH.NF;u++){
        Bellman_Ford(SETT.GF,u,p);
        // calcule la densité (nombre d'arcs) de la boule couverte
        // par l'arbre de racine u
        M[u]=SETT.GF->d[u];
        for(v=0;v<GRAPH.NF;v++) if(p->parent[v]>=0) M[u] += SETT.GF->d[v];
      }
      free_param_bellman(p);
      PrintDistribution(M,GRAPH.NF,10,"monotonic volume");
      free(M);
    }break;

    case CHECK_RADIUS:{
      param_bfs *p=new_param_bfs();
      int u,x=GRAPH.NF-1;
      p->clean=1;
      for(u=0;u<GRAPH.NF;u++){
        bfs(SETT.GF,u,p);
        if(p->n<GRAPH.NF){ x=-1; break; } /* non connexe */
        x=min(x,p->radius);
      }
      free_param_bfs(p);
      printf("radius: ");
      if(x<0) printf("%s","+∞");
      else printf("%i",x);
      printf("\n");
    }break;

    case CHECK_BALL:{
      param_bfs *p=new_param_bfs();
      p->hmax=MEM(CPARAM,0,int);
      p->clean=1; // pour effacer le bfs
      NALLOC(int,B,GRAPH.NF); // B[u]=|ball(u,r)|
      for(int u=0;u<GRAPH.NF;u++){
        bfs(SETT.GF,u,p);
        B[u]=p->n;
      }
      printf("- ball radius: %d\n",p->hmax);
      free_param_bfs(p);
      PrintDistribution(B,GRAPH.NF,10,"ball size");
      free(B);
    }break;

    case CHECK_GIRTH:{
      param_bfs *p=new_param_bfs();
      int u,x=1+GRAPH.NF;
      p->clean=1;
      for(u=0;u<GRAPH.NF;u++){
        bfs(SETT.GF,u,p);
        if(p->cycle>0) x=min(x,p->cycle);
      }
      free_param_bfs(p);
      if(x>GRAPH.NF) x=-1;
      printf("girth: %i%s\n",x,(x<0)?" (undefined)":"");
    }break;

    case CHECK_PATHS:{ /*  sort tous les chemins de x à y */
      path *P=new_path(SETT.GF,NULL,GRAPH.NF); /* chemin vide d'au plus GRAPH.NF sommets */
      P->P[0]=MEM(CPARAM,0,int);           /* sommet début */
      P->P[1]=MEM(CPARAM,sizeof(int),int); /* sommet fin */
      if((P->P[0]<0)||(P->P[1]<0)||(P->P[0]>=GRAPH.NF)||(P->P[1]>=GRAPH.NF)) Erreur(37);
      int u,v=NextPath(SETT.GF,P,-1); /* initialise le premier chemin */
      while(v){
        for(u=0;u<P->n;u++) printf("%i ",P->P[u]);
        printf("\n");
        v=NextPath(SETT.GF,P,0);
      }
      free_path(P);
    }break;

    case CHECK_ISO:{
      cstring s=ARGV[MEM(CPARAM,0,int)];
      graph* H=File2Graph(s,34);
      int *P=Isomorphism(SETT.GF,H);
      printf("H: %s\n#tests: %i\n",s,H->int1);
      if(P==NULL) printf("Non-isomorphic.\n");
      else{
        PrintMorphism("Isomorphism G->H:\n",P,GRAPH.NF);
        free(P);
      }
      free_graph(H);
    }break;

    case CHECK_SUB:{
      cstring s=ARGV[MEM(CPARAM,0,int)];
      graph* H=File2Graph(s,34);
      graph* S=Subgraph(SETT.GF,H);
      printf("H: %s\n#tests: %i\n",s,H->int1);
      if(S==NULL) printf("G is not a subgraph of H.\n");
      else{
        printf("Subgraph S of H isomorphic to G:\n");
        PrintGraph(S);
        PrintMorphism("Isomorphism S->G:\n",S->pint1,S->n);
        free_graph(S);
      }
      free_graph(H);
    }break;

    case CHECK_ISUB:{
      cstring s=ARGV[MEM(CPARAM,0,int)];
      graph* H=File2Graph(s,34);
      int *X=InducedSubgraph(H,SETT.GF);
      printf("H: %s\n#tests: %i\n",s,SETT.GF->int1);
      if(X==NULL) printf("H is not an induced subgraph of G.\n");
      else{
        int u;
        printf("Vertices of the induced subgraph S:");
        for(u=0;u<H->n;u++) printf(" %i",X[u]);
        for(u=0;u<H->n;u++) SETT.GF->pint1[u]=X[u];
        PrintMorphism("\nIsomorphism H->S:\n",SETT.GF->pint1,H->n);
        free(X);
      }
      free_graph(H);
      }break;

    case CHECK_MINOR:{
      cstring s=ARGV[MEM(CPARAM,0,int)];
      graph* H=File2Graph(s,34);
      int *C=Minor(H,SETT.GF);
      printf("H: %s\n#tests: %i\n",s,H->int1);
      if(C==NULL) printf("H is not a minor of G.\n");
      else{
        int c,u;
        printf("Model of H in G:\n");
        for(c=0;c<H->n;c++){ /* pour chaque couleur c */
          printf("%i -> {",c);
          for(u=0;u<GRAPH.NF;u++) /* on affiche les sommets de la couleur c */
            if(C[u]==c) printf(" %i",u);
          printf(" }\n");
        }
        free(C);
      }
      free_graph(H);
      }break;

    case CHECK_INFO:{
      printf("- command: %s\n",MakeCMD(NULL,0,ARGC)); // ne pas libérer ce pointeur
      printf("- seed: %u\n",SETT.SEED);
      printf("- time to generate or load the graph: %s\n",TopChrono(0));
      int *R=SortGraph(SETT.GF,1);
      printf("- time to traverse and sort the graph: %s\n",TopChrono(0));
      if(R){
        printf("- simple and undirected: %s\n",R[6]?"yes":"no");
        printf("- geometric (X,Y positions): %s\n",SETT.GF->xpos?"yes":"no");
        printf("- edge-weights: %s\n",SETT.GF->W?"yes":"no");
        printf("- #nodes: %s\n",millier(GRAPH.NF));
        printf("- #arcs: %s\n",millier(R[2]));
        printf("- #self-loops: %s\n",millier(R[0]));
        printf("- #multi-arcs: %s\n",millier(R[1]));
        printf("- #asymmetric relations: %s\n",millier(R[3]));
        printf("- #node IDs < 0: %s\n",millier(R[4]));
        printf("- #node IDs ≥ n: %s\n",millier(R[5]));
        printf("- maximum degree: %s\n",millier(R[7]));
        printf("- minimum degree: %s\n",millier(R[8]));
        printf("- #isolated nodes: %s\n",millier(R[9]));
      }else printf("- empty graph\n");
      printf("- memory space: %s bytes\n",millier(SizeOfGraph(SETT.GF)));
    }break;

    case CHECK_SIMPLIFY:{
      int u,v,d,i;
      SortGraph(SETT.GF,0);
      for(u=0;u<GRAPH.NF;u++){
        d=SETT.GF->d[u];
        for(i=0;i<d;i++){
          v=SETT.GF->L[u][i];
          if(((v>u)||((Q->loop)&&(v==u)))&&
             ((i==0)||(v!=SETT.GF->L[u][i-1]))) printf("%i-%i\n",u,v);
        }
      }
      }break;

    case CHECK_RS_CLUSTER:
      RS_Start("cluster",RS_NI_FP,SETT.GF);

      /* paramètre */
      k=MEM(CPARAM,0,int); /* k=paramètre */
      if(k==-1) k=ceil(sqrt((double)GRAPH.NF)); /* ici k>=1, toujours */
      if(k==-2) k=GRAPH.NF;
      printf("- parameter: %i\n",k); /* ici k>=1, toujours */
      if(k<1) Erreur(6); /* k=0: valeur impossible */
      if(SETT.VARIANT) printf("- variant: %i\n",SETT.VARIANT);
      BARRE;

      /* construit, teste, puis libère les tables */
      rs_cluster_tables *RT=rs_cluster(SETT.GF,k); /* construit */
      routing_test(SETT.GF,RT,(rt_length)rs_cluster_length,-1,NULL); /* teste */
      free_rs_cluster_tables(RT); /* libère */
      break;

    case CHECK_RS_DCR:{
      RS_Start("dcr",RS_NI_FP,SETT.GF);

      /* paramètre */
      k=MEM(CPARAM,0,int); /* k=paramètre */
      if(k==-1) k=ceil(Minimize(func1,&GRAPH.NF,1,GRAPH.NF,0)); /* ici k>=1 */
      if(k==-2) k=GRAPH.NF;
      printf("- parameter: %i\n",k); /* ici k>=1, toujours */
      if(k<1) Erreur(6); /* il faut k>0 */
      if(SETT.VARIANT) printf("- variant: %i\n",SETT.VARIANT);
      BARRE;

      /* construit, teste, puis libère les tables */
      rs_dcr_tables *RT=rs_dcr(SETT.GF,k);
      routing_test(SETT.GF,RT,(rt_length)rs_dcr_length,-1,RT->dist);
      free_rs_dcr_tables(RT);
    }break;

    case CHECK_RS_AGMNT:{
      RS_Start("agmnt",RS_NI_FP,SETT.GF);

      /* paramètre */
      SETT.VARIANT |= 4; // bit-2 a 1 ssi AGMNT
      k=MEM(CPARAM,0,int); /* k=paramètre */
      if(k==-1) k=ceil(Minimize(func1,&GRAPH.NF,1,GRAPH.NF,0)); /* ici k>=1 */
      if(k==-2) k=GRAPH.NF;
      printf("- parameter: %i\n",k); /* ici k>=1, toujours */
      if(k<1) Erreur(6); /* il faut k>0 */
      BARRE;

      /* construit, teste, puis libère les tables */
      rs_dcr_tables *RT=rs_dcr(SETT.GF,k);
      routing_test(SETT.GF,RT,(rt_length)rs_agmnt_length,-1,RT->dist);
      free_rs_dcr_tables(RT);
    }break;

    case CHECK_RS_TZRPLG:{
      RS_Start("tz rplg",RS_L_FP,SETT.GF);

      /* paramètre */
      double t=MEM(CPARAM,0,double); /* t=paramètre (exposant du RPLG) */
      if((SETT.VARIANT<2)&&(0<t)&&(t<2)) Erreur(6); /* valeurs impossibles */
      if((SETT.VARIANT==2)&&(t<1)) Erreur(6); /* valeurs impossibles */
      printf("- parameter: %g\n",t);
      BARRE;

      /* construit, teste, puis libère les tables */
      rs_tzrplg_tables *RT=rs_tzrplg(SETT.GF,t);
      routing_test(SETT.GF,RT,(rt_length)rs_tzrplg_length,-1,NULL); /* routage */
      free_rs_tzrplg_tables(RT); /* libère les tables */
    }break;

    case CHECK_RS_BC:{
      RS_Start("bc",RS_L_FP,SETT.GF);

      /* paramètre */
      k=MEM(CPARAM,0,int); /* k=paramètre */
      printf("- parameter: %i\n",k); /* ici k>=0, toujours */
      if(k<0) Erreur(6); /* k=0 est possible */
      BARRE;

      /* construit, teste, puis libère les tables */
      rs_bc_tables *RT=rs_bc(SETT.GF,k); /* construit */
      routing_test(SETT.GF,RT,(rt_length)rs_bc_length,-1,RT->dist); /* teste */
      free_rs_bc_tables(RT); /* libère les tables */
    }break;

    case CHECK_RS_HDLBR:{
      RS_Start("hdlbr",RS_NI_FP,SETT.GF);

      /* paramètre */
      k=MEM(CPARAM,0,int); /* k=paramètre */
      if(k==-1) k=ceil(sqrt((double)GRAPH.NF)); /* ici k>=1, toujours */
      k=min(k,GRAPH.NF); /* pas plus que le nombre de sommets */
      printf("- parameter: %i\n",k); /* ici k>=1, toujours */
      if(k<=0) Erreur(6); /* k<=0: valeur impossible */
      BARRE;

      /* construit, teste, puis libère les tables */
      rs_hdlbr_tables *RT=rs_hdlbr(SETT.GF,k);
      routing_test(SETT.GF,RT,(rt_length)rs_hdlbr_length,-1,NULL); /* routage */
      free_rs_hdlbr_tables(RT); /* libère les tables */
    }break;

    default: if(SETT.CHECK==CHECK_ON) break;
      Erreur(47); // on ne devrait jamais avoir cette erreur
    }// fin du switch(SETT.CHECK)

    free(CPARAM),CPARAM=NULL; /* supprime les paramètres pour SETT.CHECK */
    free(FPARAM),FPARAM=NULL; /* supprime les paramètres pour FILTER */
    if(SETT.GF!=Q->G) free_graph(SETT.GF),SETT.GF=NULL; /* supprime le graphe (évite le double-free) */
  }
  /* fin du "if(SETT.CHECK)" */

  free_query(Q),Q=NULL; /* supprime la requête */
  TopChrono(-1); /* libère tous les chronos */
  return 0; /* fin de gengraph */
}
