#include "sets.h"
#include "misc.h"


int SetCmp(int *T1, int *T2, int n1, int n2)
/*
  Compare deux tableaux d'entiers T1 et T2 de taille n1 et n2 triés
  par ordre croissant. Les tableaux peuvent être de taille nulle. La
  valeur renvoyée est un entier interprété en binaire comme suit:

  bit-0: 1 ssi T1 intersecte T2 (possède au moins 1 élément commun)
  bit-1: 1 ssi T1 égale T2
  bit-2: 1 ssi T1 est strictement inclus dans T2
  bit-3: 1 ssi T2 est strictement inclus dans T1

  Les valeurs possibles sont donc: 0,1,2,3,4,5,8,9 (=[0,9]\{6,7})
  La complexité est O(n1+n2).
*/
{
  if(n1==0) return (n2==0)? 2:4;
  if(n2==0) return 8;
  // ici T1 et T2 contiennent au moins 1 élément

  if((T1[n1-1]<T2[0])||(T2[n2-1]<T1[0])) return 0; // cas trivial de disjonction

  int i1,i2,r;
  i1=i2=0;
  r=14; // tous les bits à 1 sauf b0

  while((i1<n1)&&(i2<n2)){
    if(T1[i1]==T2[i2]){
      i1++; i2++; // T1 et T2 ont un élément en commun
      r |= 1; continue; // met b0
    }
    r &= 13; // annule b1 (15-2) car T1<>T2
    if(T1[i1]<T2[i2]){
      i1++; // T1 contient des éléments qui ne sont pas dans T2
      r &= 11; // annule b2 (15-4) car T1 ne peux pas contenir T1
    }else{
      i2++; // T2 contient des éléments qui ne sont pas dans T1
      r &= 7; // annule b3 (15-8) car T2 ne peux pas contenir T1
    }
  }

  if(i1<n1) r &= 9; // annule b2 et b1 (15-4-2)
  if(i2<n2) r &= 5; // annule b3 et b1 (15-8-2)
  if(r&2)   r &= 3; // annule b3 et b2 (15-8-4)

  return r;
}


bool NextPermutation(int* P, int n, int const *C)
/*
  Génère, à partir d'une permutation P de [0,n[, la prochaine
  permutation dans l'ordre lexicographique suivant les contraintes
  (intervalles de positions) définies par le tableau C. On ne permute
  les éléments de P que si leurs positions sont dans l'intervalle
  [C[t-1],C[t][ pour un certain indice t, en posant C[-1]=0 par
  convention. Mettre C=NULL s'il n'y a pas de contrainte particulière.
  On renvoie 1 si la prochaine permutation a pu être déterminée et 0
  sinon, c'est-à-dire si P était la dernière permutation. Dans ce
  dernier cas la permutation la plus petite selon l'ordre
  lexicographique est renvoyée, soit P[i]=i.

  La fonction continue de fonctionner si C=NULL et si les valeurs de P
  ne sont pas strictement dans [0,n[, à savoir construire la prochaine
  permutation selon l'ordre lexicographique. Cela ne marche pas si
  C<>NULL (voir l'exemple ci-après). Cependant, lorsque la dernière
  permutation est atteinte, la plus petite devient P[i]=i.

  On peut allouer et initialiser P avec ALLOCZ(P,k,_i) ou, si le tableau
  P existe déjà, avec NextSet(P,-1,k). Les valeurs de C doivent être
  croissantes. Les zéros en début du tableau C n'ont pas d'effet, de
  même que les valeurs égales consécutives. L'algorithme est en O(n)
  même en moyenne.

  On l'utilise comme ceci:

  Ex1: C=NULL.

    NextSet(P,-1,n); do{
      ...;
      PRINTT(P,n); // traitement de P
      ...;
    }while(NextPermutation(P,n,C));

  Ex2: C={2,3,5}, ce qui signifie qu'on ne peut permuter que les indices
  {0,1}{2}{3,4}:

                   0 1 2 3 4  (positions dans P)
              P = {a,b,c,d,e}
                  {a,b,c,e,d}
                  {b,a,c,d,e}
                  {b,a,c,e,d}

  Attention ! la permutation doit être initialement compatible avec C,
  c'est-à-dire une permutation qui peut être obtenue à partir de la plus
  petite P[i]=i. Sinon le résultat peut ne plus être une permutation.
  Par exemple, si P={3,2,1,0,4} et C={3,5}, alors NextPermutation(P,5,C)
  donnera P={0,1,2,4,0}. Pour l'éviter, il faudrait mettre un qsort()
  comme suggéré dans le source.

  Évidemment, il y a beaucoup moins de permutations dès que le nombre de
  contraintes augmente. Par exemple, si C contient k intervalles de même
  longueur, alors le nombre de permutations sera de (n/k)!^k au lieu de
  n!. Le rapport des deux nombres est d'environ k^n.

  Concrêtement, pour :
  - n=9 et k=3, on a 216 permutations au lieu de 362.880 (k^n=19.683)
  - n=12 et k=3, on a 13.824 permutations au lieu de 479.001.600
    (k^n=531.441)

  Le dernier élément de C doit être égale à n (sentinelle), le premier
  étant omis car il vaut toujours 0. Donc C est un tableau avec au plus
  n éléments. Si C=NULL, alors il n'y a pas de contrainte particulière,
  ce qui est identique à poser C[0]=n.

  On se base sur l'algorithme classique appliqué sur les positions i,j
  de l'intervalle [a,b[ = [C[t-1],C[t][ :

  1. Trouver le plus grand index i∈[a,b-1[ tel que P[i] < P[i+1]. S'il
     n'existe pas, c'est que P est la plus grande permutation.
  2. Trouver le plus grand indice j∈[a,b[ tel que P[i] < P[j].
  3. Échanger P[i] avec P[j].
  4. Renverser la suite de P[i+1] jusqu'au dernier élément P[b-1].
*/
{
  int const T[]={n}; // sert si C=NULL
  if(C==NULL) C=T; // C[0]={n}

  int i,j,a,b,c;
  b=C[a=j=0]; // j=indice de la prochaine valeur à lire dans C

  // étape 1: on cherche le plus grand i∈[a,b-1[ tq P[i]<P[i+1]
  for(i=-1;;){ // sentinelle
    for(c=a;c<b-1;c++) if(P[c]<P[c+1]) i=c;
    if(i>=0) break; // ici on a trouvé un i tq P[i]<P[i+1]
    for(c=a;c<b;c++) P[c]=c; // on réinitialise P[a]...P[b-1]
    // qsort(P+a,b-a,sizeof(*P),fcmp_int);
    if(b==n) return false; // alors on a fini d'examiner C
    a=b, b=C[++j]; // [a,b[=nouvel intervalle
  }

  // étape 2: on cherche le plus grand j∈[i+1,b[ tq P[i]<P[j]
  for(j=c=i+1;c<b;c++) if(P[i]<P[c]) j=c;

  // étape 3: échange P[i] et P[j]
  SWAP(P[i],P[j]);

  // étape 4: renverse P[i+1]...P[b-1]
  for(++i,--b;i<b;i++,b--) SWAP(P[i],P[b]);

  return true;
}


bool NextSet(int* S, int n, int k)
/*
  Calcule les sous-ensembles de k entiers de [0,n[. Si n<0, alors S
  est initialisé au plus petit ensemble possible, soit S={0,1,2,
  ...,k-1}. L'idée est de maintenir une sorte de compteur S qui
  représente le sous-ensemble courant et qui va passer par tous les
  sous-ensembles possibles. Les éléments sont toujours rangés dans
  l'ordre croissant. On renvoie 1 si on a pu construire le prochain
  sous-ensemble, et 0 si S était le dernier sous-ensemble. Dans ce cas
  l'ensemble le plus petit est écrit dans S. On l'utilise comme ceci:

  NextSet(S,-1,k);
  do{
    ...;
    PRINTT(S,k); // traitement de S
    ...;
  }while(NextSet(S,n,k));

  On peut facilement en déduire un algorithme pour générer des
  multi-ensembles, comme par exemple tous les multi-ensembles du type
  [2,0,0,2,1,0] comprennant 3 fois 0, 1 fois 1 et 2 fois 2:
  NextMultiSet(S,C,k) avec C=[3,1,2] (voir la fonction ggosset()).

  La stratégie pour "incrémenter" S est la suivante : on essaye
  d'incrémenter S[i] (au départ i=0) tout en restant strictement
  inférieur à l'élément suivant S[i+1]. Si cela marche on a trouvé le
  prochain sous-ensemble, sinon on pose S[i]=i et on recommence avec
  indice i suivant. Si S[k-1] atteint n c'est que S était le dernier
  sous-ensemble.

  L'algorithme est en O(k) dans le pire des cas, mais de manière
  amortie c'est beaucoup moins car on incrémente moins souvent S[j]
  que S[i] si j>i.
*/
{
  int i=0,j,s;

  if(n<0){
    for(;i<k;++i) S[i]=i;
    return true;
  }

  while(i<k){
    s=++S[j=i++];
    if(i==k){ if(s<n) return true; }
    else{ if(s<S[i]) return true; }
    S[j]=j;
  }

  return false;
}


bool NextArrangement(int* S, int* P, int n, int k)
/*
  Permet de générer tous les arrangements de k entiers de
  [0,n[. L'arrangement est représenté par les tableaux S et P de k
  entiers. S représente un ensemble de k entiers et P une permutation
  de [0,k[. Ainsi, l'arrangement A=(4,2,7,3) est représenté par
  S=(2,3,4,7) et P=(2,0,3,1). Autrement dit A[i]=S[P[i]] pour tout
  i=0...k-1.

  L'idée est d'essayer d'incrémenter le double compteur S,P. On
  incrémente P en premier avec NextPermutation(). Si on est arrivé à
  la fin de P, on incrémente S avec NextSet(). Si n<0, alors S et P
  sont initialisés au plus petit arrangement possible, soit S = P =
  (0,1,2, ...,k-1). On renvoie 1 si on a pu trouver le prochain
  arrangement, 0 si c'était le dernier arrangement possible. Dans ce
  cas l'arrangement le plus petit est écrit dans S,P.
*/
{
  if(n<0){
    int i;
    for(i=0;i<k;++i) S[i]=P[i]=i;
    return true;
  }
  if(!NextPermutation(P,k,NULL)) return NextSet(S,n,k);
  return true;
}


int* NextPart(int* S, int n, int s, int* C)
/*
  Permet de générer toutes les suites S de n>0 entiers >=0 dont la
  somme fait s et dont la i-ème part S[i] ne dépasse pas C[i]. Il faut
  que s <= ∑_{i=0}^{n-1} C[i], n=1 est possible, de même que C[i]=s.

  Initialement S est la suite courante de somme s et on renvoie dans S
  la prochaine suite (la fonction renvoie aussi S). On renvoie NULL si
  on a atteint la dernière suite, et on remplit S avec le première
  suite. Si S=NULL, alors S est allouée et initialisée à la première
  suite. La première suite de somme s est obtenue en remplissant
  autant que possible les parts S[n-1],S[n-2],...

  L'algorithme est le suivant:
   1. on détermine le plus grand indice j tq S[j]>0
   2. si j=0, alors on a finit: on va à l'étape 6 avec x=s+1 et i=-1
   3. on détermine le plus grand indice i<j tq S[i] peut être augmenté
   4. on calcule x = ∑_{j=i+1}^{n-1} S[i]
   5. on incrémente S[i]
   6. on remplit S[i+1]...S[n-1] avec la première suite de somme x-1

  On l'utilise comme ceci:

  int s=n/2;
  NALLOCZ(int,C,n,1); // compteur binaire avec au plus n/2 valeurs 1
  int *S=NextPart(NULL,n,s,C); // initialisation de S à 0
  do{ PRINTT(S,n); // traitement de la partition S
      ...;
  }while(NextPart(S,n,s,C));

  Exemple: s=n=5

  C = 1 2 2 1 1
  S = 0 1 2 1 1
      0 2 1 1 1
      0 2 2 0 1
      0 2 2 1 0
      1 0 2 1 1
      1 1 1 1 1
      1 1 2 0 1
      1 1 2 1 0
      1 2 0 1 1
      1 2 1 0 1
      1 2 1 1 0
      1 2 2 0 0
*/
{
  int x,i,j,r;

  i=0;
  r=(S==NULL);
  if(r) ALLOC(S,n);
  else i=n-1;

  // calcule le plus grand indice i tq S[i]>0
  while((i>0)&&(S[i]==0)) i--;
  x=S[i--]; // rem: si i=0, alors i -> -1

  // calcule le plus grand indice j<i tq S[j] peut être augmenté
  while((i>=0)&&(S[i]==C[i])) x += S[i--];

  if(i>=0){ S[i]++; s=x-1; } // si cet indice n'existe pas i<0 => FIN

  // écrit la première suite de somme s dans S[i+1]...S[n-1]
  for(j=n-1;j>i;j--){
    x=max(s,0);
    x=min(C[j],x);
    S[j]=x;
    s -= x;
  }

  // on retourne S sauf si i<0 et r=0 (<=> FIN )
  return ((i<0)&&(!r))? NULL : S;
}


int* NextIntPartition(int* S, int n, int* t)
/*
  NON UTILISÉ

  Permet de générer toutes les partitions d'un entier n>0 dans l'ordre
  lexicographique croissant. L'entier retourné dans *t est le nombre
  de parts de la partition renvoyée. Il est possible de mettre t=NULL
  et dans ce cas le nombre de parts n'est pas renvoyé.  Si S=NULL,
  alors S est allouée (de taille n) et initialisée à la première
  partition de n, soit S={1,...,1}. Dans tous les cas, S est renvoyée.
  Si S valait la dernière partition de n, soit S={n}, alors NULL est
  renvoyé et *t=1.

  On l'utilise comme ceci:

  int t; // t=pour connaître le nombre de parts
  int *S=NextIntPartition(NULL,n,&t); // initialisation de S
  do{ PRINTT(S,t); // traitement de la partition S en t parts
      ...;
  }while(NextIntPartition(S,n,&t));

  S = 1 1 1 1 1 1
  S = 1 1 1 1 2
  S = 1 1 1 3
  S = 1 1 2 2
  S = 1 1 4
  S = 1 2 3
  S = 1 5
  S = 2 2 2
  S = 2 4
  S = 3 3
  S = 6

  La complexité en temps est constante en moyenne. L'algorithme est
  basé sur http://jeromekelleher.net/category/combinatorics.html.
*/
{
  static int k=-1; // k en statique pour aller plus vite
  if((S==NULL)||(k<0)){ // première fois ?
    if(S==NULL) ALLOC(S,n); // alloue S
    S[k=1]=n; S[0]=0; // pour initialiser S
  }

  if(k==0) return NULL; // dernière part atteinte
  int y=S[k--]-1;
  int x=S[k]+1;
  while(x<=y) S[k++]=x, y-=x;
  S[k]=x+y;
  if(t) *t=k+1; // nombre de parts
  return S;
}


int* RandomIntPartition(int* S, int n)
/*
  NON UTILISÉ

  Produit une partition aléatoire uniforme de l'entier n>0. Le tableau
  S doit être de taille n au moins. Si S=NULL, il est alloué et
  renvoyé. En retour S[i] représente le nombre de fois où la valeur
  i+1 est dans la partition. La complexité moyenne de l'algorithme est
  en O(n^1.25).

  L'algorithme à rejet ci-dessous calcule une partition S =
  (Z_1,...,Z_n) de n, Z_i étant le nombre de fois où l'entier i>0
  apparaît dans la partition:

  1. Soit X=-𝜋/√(6n).

  2. Générer n-1 variables indépendantes Z_2,...,Z_n, où Z_i suit une
     loi géométrique de paramètre p_i=1-exp(X)^i, donnant le nombre
     d'échecs avant le 1er succès de probabilité p_i. Pour générer une
     telle variable il suffit de faire Z_i = floor{ ln(U) / ln(1-p_i)
     } = floor{ ln(U) / (i*X) } où U=RAND01(). Poser Z_1 = n - ∑_{i=2}^n
     i*Z_i.

  3. Si Z_1<0 ou ln(RAND01())>Z_1*X, recommencer en 2.

  D'après [AD15] le nombre de répétitions moyen est au plus
  2*𝜋*(6n)^(1/4) < 10*n^0.25. On peut faire O(1) répétitions, mais
  c'est bien plus compliqué. En fait, l'algorithme pourrait être
  accéléré car, avec grande probabilité (cf. Erdos-Lehner 1941), la
  plus grande part est proche de 2c*√n*log(n) où c=𝜋/√6 et donc Z_i=0
  lorsque i>>√n*log(n). Donc on pourrait utiliser un seul RAND()
  pour déterminer à partir de quelle valeur de i on met tous les
  Z_i=0. Il est montré dans [AD15, pp. 22] qu'il est possible de faire
  O(√n) appels à RAND() pour générer tous les Z_i.

  Une méthode qui génère aussi une partition aléatoire, mais pas
  uniformément, consiste à tirer un tableau S aléatoire de taille n
  dont les valeurs sont entières et >=0 et dont la somme fait n ce qui
  peut se faire avec la ligne de code suivante:
  ALLOC0(S,n); for(i=0;i<n;++i) S[randomu(n)]++;
*/
{
  if(S==NULL) ALLOC(S,n);
  double const x=-M_PI/sqrt(6*n);
  int i,s; // s=S[0]=Z_1
  double p;

  do{
    s=n; i=1; p=x;
    while((s>=0)&&(i<n)){
      p += x; // au début p=2*x
      S[i]=(int)(log(RAND01())/p); // S[i] = Z_{i+1} = ln(U)/((i+1)*x)
      s -= (i+1)*S[i];
      i++;
    }
  }while((s<0)||(log(RAND01())>x*s));

  S[0]=s;
  return S;
}
