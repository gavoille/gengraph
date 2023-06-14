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

  graph* C=MatrixToGraph(Mptr,k);
  free(Mptr);
  return C;
}
