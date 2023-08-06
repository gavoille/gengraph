/***********************************
         ROUTINES POUR LES
          FONCTIONS adj()
***********************************/

#include "graph_adjacency.h"
#include "cli.h"


extern inline double Norme_dxy(query const* Q, double dx, double dy);

extern inline double dist_ij(query const* Q);


double distgone(query const* Q, int i, int p, int k, double w)
/*
  Calcule la distance P_i(u,v) entre les points u=(Q->pos[Q->i].x,
  Q->pos[Q->i].y) et v=(Q->pos[Q->j].x, Q->pos[Q->j].y). Elle n'est pas
  symétrique en u et v. Il s'agit de la "distance p-gone" (un polygone
  régulier à p côtés) relative à la direction i (axe d'angle i*2𝜋/k)
  entre les points d'indice u et v, restreint au cône de visibilité
  d'angle w*(p-2)*𝜋/p (d'angle w*𝜋 si p est infini, c'est-à-dire si
  p<3), avec w=0...1 (voir aussi la définition du thetagone dans
  l'aide en ligne). Ici, k>0 est le nombre de directions. La fonction
  renvoie DBL_MAX si la distance est infinie ce qui est possible avec
  l'étape 1 de l'algorithme. L'algorithme est en O(1), notamment
  indépendant de p et k.

  Soient a_j (j=0...p-1) les sommets du p-gone P_i de rayon unité avec
  a_0=u et numérotés consécutivement en tournant dans le sense
  positif. Soit c le centre de P_i. Donc dist(u,c)=1, les a_j étant
  sur un cercle de rayon unité. On remarque que l'angle (u,a_j) est
  indépendant du rayon du p-gone, il ne dépant que de j. En fait,
  l'angle (a_j,u,a_{j+1}) vaut la moitié de l'angle (a_j,c,a_{j+1}),
  soit 𝜋/p. L'angle entre deux côtés consécutifs d'un p-gone vaut
  (p-2)*𝜋/p.

  L'algorithme de calcul pour distgone(u,v) est le suivant:

  1. Trouver la direction j tq (u,v) soit dans le cône de visibilité
     et dans la région [(u,a_j),(u,a_{j+1})[.  Si j n'existe pas,
     alors on renvoit une distance infinie. Si p est infini, a_j est
     simplement sur la droite (u,v).

  2. On calcule l'intersection v' entre les droites (u,v) et
     (a_j,a_{j+1}). Si p est infini, v'=a_j. L'intersection existe
     forcément. Eventuellement v est sur la droite (u,a_j).

  3. distgone(u,v)=dist(u,v)/dist(u,v').

*/
{
  int j;
  double xu,xv,dxc,dxa,dxb,dxv;
  double yu,yv,dyc,dya,dyb,dyv;
  double hv,A,Ac,Aw;

  xu=Q->pos[Q->i].x,yu=Q->pos[Q->i].y; // coordonnées de u
  xv=Q->pos[Q->j].x,yv=Q->pos[Q->j].y; // coordonnées de v
  Ac=(double)i*M_2xPI/k; // angle (u,c), c=centre de P_i
  dxc=cos(Ac),dyc=sin(Ac); // coordonnées du centre c dans le repère u

  dxv=xv-xu;dyv=yv-yu; // coordonnées de v dans repère u
  hv=hypot(dxv,dyv); // |v-u|=dist(u,v)
  if(hv==0) return 0; // si u,v ont les mêmes coordonnées

  /*
    Rappel: Si a et b sont deux vecteurs, alors le produit scalaire
    (dot product) est le réel a.b = xa*xb + ya*yb = |a|*|b|*cos(a,b),
    où |a|=hypot(xa,ya)=sqrt(xa^2 + ya^2). Notons aussi que
    |a|*|b|*sin(a,b) = det(xa,ya,xb,yb). Donc le signe de cos(a,b) est
    celui de xa*xb + ya*yb. Pour calculer sin(a,b) il faut faire une
    rotation de +𝜋/2 au vecteur a et calculer cos(a',b) où
    a'=(-ya,xa). Donc sin(a,b) = cos(a',b) = (-ya*xb + xa*yb) /
    (|a|*|b|). Et le signe de sin(a,b) est celui de xa*yb - ya*xb =
    det(xa,ya,xb,yb).
  */

  // Aw=demi-angle du cône de visibilité
  Aw=w*M_PI_2; // si p infini
  if(p>2) Aw *= (double)(p-2)/p; // si p est fini

  /*
    Il faut bien sûr que (u,v) soit dans le cône de visibilité. La
    bissectrice de ce cône est l'axe (u,c) et son angle est
    w*(p-2)𝜋/p (w*𝜋 si p infini). On note (w1,u,w2) le cône en
    question. Il faut que (u,v) soit entre (u,w1) (compris) et (u,w2)
    (non compris). Donc si sin(w1,u,v) < 0 ou si sin(w2,u,v) > 0 alors
    il n'existe pas de j (et donc on retourne une distance infinie).
  */

  A=Ac-Aw; // A=angle (c,w1)
  dxa=cos(A);dya=sin(A); // coordonnées de w1 relatif à u
  if(det(dxa,dya,dxv,dyv)<0) return DBL_MAX; // v avant w1

  A=Ac+Aw; // A=angle (c,w2)
  dxa=cos(A);dya=sin(A); // coordonnées de w2 relatif à u
  if(det(dxa,dya,dxv,dyv)>=0) return DBL_MAX; // v après ou sur w2

  /*
    Ici v est dans le cône de visibilité et donc la droite (uv)
    intersecte P_i en un point v'.
  */

  Ac -= M_PI; // Ac=Ac-𝜋

  /* Cas p infini */
  if(p<3){
    /*
      On raisone dans le repère u.  On pose c'=(dyc,-dxc),
      c'est-à-dire une rotation de -𝜋/2 de (u,v). On a |uc'|=1. On
      calcule l'angle A=(uv,uc'), en fait cos(A). On obtient v' en
      tournant autour de c d'un angle Ac-𝜋+2A ...
     */
    A=acos(det(dxv,dyv,dxc,dyc)/hv); // A=acos((dxv*dyc-dyv*dxc)/hv);
    A=Ac+2*A;
    dxa=dxc+cos(A);dya=dyc+sin(A);
    return hv/hypot(dxa,dya);
  }

  /*
    Cas p fini.  On cherche j de sorte qu'en tournant dans le sens
    positif, le vecteur (u,v) soit compris entre (u,a_j) (compris) et
    (u,a_{j+1}) (non compris). La droite (u,v) intersecte le segment
    [a_j, a_{j+1}[. L'indice j recherché est l'entier tq: (j-1)*𝜋/p <=
    angle(a_1,u,a_j) < j*𝜋/p. Et donc, j=1+floor{acos(a_1,u,v)/(𝜋/p)}.
  */

  double const Ap=M_2xPI/p; // valeur souvent utilisée
  A=Ac+Ap; // angle (c,a_1)
  dxa=dxc+cos(A);dya=dyc+sin(A); // coordonnées de a_1 relatif à u

  // Aw=cos(a_1,u,v) = (a_1-u).(v-u) / dist(a_1,u)*dist(u,v)
  Aw=det(dxa,-dya,dyv,dxv)/(hypot(dxa,dya)*hv);
  j=(int)((acos(Aw)*(double)p)/M_PI); // en fait, la variable j vaut "j-1"
  A += Ap*j; // angle (c,a_j): on part de a_1, donc on décale de j-1 cônes
  dxa=dxc+cos(A);dya=dyc+sin(A); // coordonnées de a_j relatif à u
  A += Ap; // angle (c,a_{j+1})
  dxb=dxc+cos(A)-dxa;dyb=dyc+sin(A)-dya; // vecteur (a_j,a_{j+1})

  /*
    Calcule l'unique intersection entre la droite Dv définie par le
    vecteur (u,v) et la droite Dj définie par le vecteur
    (a_j,a_{j+1}). Dans le repère u, les équations sont:

    Dv: dyv*X - dxv*Y = 0
    Dj: dyb*X - dxb*Y = B avec B=dxa*dyb-dxb*dya

    car a_j=(dxa,dya) appartient à Dj.
    L'intersection (x0,y0) est (dans le repère u):
    en faisant dxv*Dj-dxb*Dv, on a: x0=dxv*B/(dxv*dyb-dxb*dyv)=dxv*A
    en faisant dyb*Dv-dyv*Dj, on a: y0=dyv*B/(dxv*dyb-dxb*dyv)=dyv*A
  */
  A=det(dxa,dya,dxb,dyb)/det(dxv,dyv,dxb,dyb);
  return hv/hypot(dxv*A,dyv*A);
}


double func1(double k, void const* n)
/*
  Fonction définie par:

                   f(k,n) := 2*n/k + (k-1)*(H(k)+1)

  avec H(k) := 1+1/2+1/3+...1/k ~ ln(k)+0.577... + 0.5/k + o(1/k),
  c'est-à-dire le k-ième nombre harmonique. Le minimum de cette
  fonction est 2*sqrt(n*ln(n*ln(n))) et est atteint pour un k ~
  0.5*sqrt(2n/ln(n/ln(n)) ce qui est toujours dans l'intervalle [1,n].
*/
{
  return 2.*(*((int const*)n))/k + (k-1.) * (log(k) + EULER_MASCHERONI + .5/k + 1.);
}


double Minimize(double (*f)(double, void const*), void *info, double ax, double bx, double tol)
/*
  Calcule et renvoie l'abscisse x0 de l'intervalle [ax,bx] du minimum
  de la fonction f(x,info). La valeur de tolérance "tol" indique la
  précision souhaitée, tol=0 signifiant la précision maximale. Pour la
  cherche d'un maximum, il suffit de prendre -f(x,info).

  L'algorithme est un mélange de la recherche selon le nombre d'or
  (afin de minimisé le nombre d'appels à f(x,info) et de
  l'interpolation quadratique (pour mieux approché la
  solution).

  Pour la recherche selon le nombre d'or, l'idée est qu'on choisit
  deux points v<w de [a,b] (au départ a=ax et b=bx), et de réduire la
  recherche à [a,w] ou à [v,b], intervalles se chevauchant. Si
  f(v)<f(w), alors le minimum ne peut être que dans [a..v..w] à cause
  du point v. On recommence donc avec [a,w] sinon avec [v,b]. Un choix
  judicieux de v et w (basé sur le nombre d'or) permet de ne calculer
  f() sur qu'un seul nouveau point.

  Pour l'interpolation quadratique, l'idée est qu'avec un point x de
  [a,b] calcule la parabole passant par f(a),f(b) et f(x), et on prend
  comme nouveau milieu le point le plus bas de la parabole dans [a,b].
  L'algorithme mélange les deux techniques.

  Voir le "free software optimize.c" du R's project dans:
  https://svn.r-project.org/R/trunk/src/library/stats/src/

  Notes sur math.h:
  - nextafter(x,y)=plus petit double après x en direction de y
  - fma(x,y,z)=x*y+z
  - fdim(x,y)=x-y si x>y, et 0 sinon
*/
{
#define K_MINIMUM        0.3819660112501051518 // = (3-sqrt(5))/2

  double a,b,d,e,p,q,r,u,v,w,x;
  double fu,fv,fw,fx,xm,tol1,tol2,tol3;

  static double eps=-1; // on ne calcule eps qu'une seule fois
  if(eps<0) eps=sqrt(nextafter(0,1)); // racine carrée du plus petit double > 0
  if(tol<=0) tol=1E-10; // en dessous, cela ne marche pas toujours !?!

  a=ax,b=bx;
  w=v=x=fma(K_MINIMUM,b-a,a); // K*(b-a)+a
  fw=fv=fx=f(x,info);

  tol1=nextafter(1,2); // le plus petit double > 1
  tol3=tol/3;
  d=e=0;

  for(;;){
    xm=(a+b)/2; // xm=milieu de [a,b]
    tol1=eps*fabs(x)+tol3;
    tol2=2*tol1;

    // critère d'arrêt
    if(fabs(x-xm)<=tol2-(b-a)/2) break;

    p=q=r=0;
    if(fabs(e)>tol1){ // fit parabola
      r=(x-w)*(fx-fv);
      q=(x-v)*(fx-fw);
      p=(x-v)*q-(x-w)*r;
      q=(q-r)*2;
      if(q>0) p=-p; else q=-q;
      r=e;
      e=d;
    }

    if((fabs(p)>=fabs(q*r/2))||(p<=q*(a-x))||(p>=q*(b-x))){
      // étape: recherche nombre d'or
      e=(x<xm)? b-x : a-x;
      d=K_MINIMUM*e;
    }
    else{ // étape: interpolation quadratique
      d=p/q;
      u=x+d;
      // u ne doit pas trop près de a ou b
      if((u-a<tol2)||(b-u<tol2)){ d=tol1; if(x>=xm) d=-d; }
    }

    // on va évaluer f en u, qui ne doit pas être trop près de x
    if(fabs(d)<tol1) u=(d>0)? x+tol1 : x-tol1;
    else u=x+d;

    fu=f(u,info); // calcul de f(u)

    // met à jour a,b,v,w,x puis recommence
    if(fu<=fx){
      if(u<x) b=x; else a=x;
      v=w; fv=fw;
      w=x; fw=fx;
      x=u; fx=fu;
    }else{
      if(u<x) a=u; else b=u;
      if((fu<=fw)||(w==x)){
        v=w; fv=fw;
        w=u; fw=fu;
      }else
        if((fu<=fv)||(v==x)||(v==w)){ v=u; fv=fu; }
    }

  }

  return x;
#undef K_MINIMUM
}


int* Dyck(int* R, int n, int k, int code)
/*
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

    int *R=Dyck(NULL,n,k,DYCK_BINOM); // R[] = 0001010010
    for(i=j=0;i<n;i++) if(R[i]) R[j++]=i;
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
    int size = (int[]){
        [DYCK_BINOM] = n,
        [DYCK_WALK] = m,
        [DYCK_WORD] = m,
        [DYCK_TREE] = m-n+1,
        [DYCK_KTREE] = m+1,
      }[code];
    ALLOC(R,size);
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
    if(randomu(s)<t) B[i]=r,t--; // B[i] = r avec proba t/s
    else B[i]=0;
  }
  if((code==DYCK_BINOM)||(code==DYCK_WALK)) return R; // NB: ici R=B

  // cherche la position r dans B de la hauteur minimum
  // commun à DYCK_WORD, DYCK_TREE et DYCK_KTREE

  r=-1;
  int h=0;

  for(i=s=0;i<m;i++){
    s += B[i]? k : -1; // s=hauteur courante = +k ou -1
    if(s<h) h=s,r=i;   // h=hauteur minimum
  }
  r=(r+1)%m; // r = position recherchée

  // DYCK_WORD: décale le mot de B et le met dans R
  if(code==DYCK_WORD){
    for(i=0;i<m;i++) R[i]=B[(i+r)%m];
    goto fin_dyck;
  }

  // DYCK_TREE: décale et construit un arbre DFS, R[v]=parent du sommet v
  // Si k>1, on fait comme si on avait k pas de 1
  if(code==DYCK_TREE){
    int u=0; // u=dernier sommet visité (=racine)
    int v=1; // v=prochain sommet à visiter (=sommet 1)
    R[0]=-1; // père de la racine

    for(i=0;i<m;i++) // parcourt toutes les valeurs de B
      if(B[t=(i+r)%m])
        while(B[t]){ // tantque c'est > 0, on monte
          R[v]=u; // père de v=dernier sommet visité
          u=v++; // met à jour le dernier sommet visité
          B[t]--;
        }
      else u=R[u]; // si c'est un 0, on descend
    goto fin_dyck;
  }

  // DYCK_KTREE: on a n nœuds internes de degré k+1
  if(code==DYCK_KTREE){
    int u=0,s=1; // u=sommet courant, indexe dans R
    R[0]=-1;     // père de la racine
    for(i=0;i<m;i++) // parcourt toutes les valeurs de B
      if(B[(i+r)%m]){
        for(t=0;t<=k;t++) R[s++]=u; // si on lit k, on pose k+1 fils
        u=s-t; // le nouveau sommet courant est le 1er fils = s-k-1=s-t
      }
      else{
        while(u%(k+1)==0) u=R[u]; // si on lit 0, on remonte tous les derniers fils
        u++; // le nouveau sommet courant est u+1
      }
    goto fin_dyck;
  }

 fin_dyck:
  free(B);
  return R;
}


int NextPermutation(int* P, int n, int const *C)
/*
  Génère, à partir d'une permutation P de [0,n[, la prochaine
  permutation dans l'ordre lexicographique suivant les contraintes
  (intervalles de positions) définies par le tableau C. On ne permute les
  éléments de P que si leurs positions sont dans l'intervalle
  [C[t-1],C[t][ pour un certain indice t, en posant C[-1]=0 par
  convention. Mettre C=NULL s'il n'y a pas de contrainte
  particulière. On renvoie 1 si la prochaine permutation a pu être
  déterminée et 0 sinon, c'est-à-dire si P était la dernière
  permutation. Dans ce dernier cas la permutation la plus petite selon
  l'ordre lexicographique est renvoyée, soit P[i]=i.

  La fonction continue de fonctionner si C=NULL et si les valeurs de P
  ne sont pas strictement dans [0,n[, à savoir construire la prochaine
  permutation selon l'ordre lexicographique. Cela ne marche pas si
  C<>NULL (voir l'exemple ci-après). Cependant, lorsque la dernière
  permutation est atteinte, la plus petite devient P[i]=i.

  On peut allouer et initialiser P avec ALLOCZ(P,k,_i) ou, si le
  tableau P existe déjà, avec NextSet(P,-1,k). Les valeurs de C
  doivent être croissantes. Les zéros en début du tableau C n'ont pas
  d'effet, de même que les valeurs égales consécutives. L'algorithme
  est en O(n) même en moyenne.

  On l'utilise comme ceci:

  Ex1: C=NULL.

    NextSet(P,-1,n);
    do{
      ...;
      PRINTT(P,n); // traitement de P
      ...;
    }while(NextPermutation(P,n,C));

  Ex2: C={2,3,5}, ce qui signifie qu'on ne peut permuter que les
  indices {0,1}{2}{3,4}:

                   0 1 2 3 4  (positions dans P)
              P = {a,b,c,d,e}
                  {a,b,c,e,d}
                  {b,a,c,d,e}
                  {b,a,c,e,d}

  Attention ! la permutation doit être initialement compatible avec C,
  c'est-à-dire une permutation qui peut être obtenue à partir de la
  plus petite P[i]=i. Sinon le résultat peut ne plus être une
  permutation. Par exemple, si P={3,2,1,0,4} et C={3,5}, alors
  NextPermutation(P,5,C) donnera P={0,1,2,4,0}. Pour l'éviter, il
  faudrait mettre un qsort() comme suggéré dans le source.

  Évidemment, il y a beaucoup moins de permutations dès que le nombre
  de contraintes augmente. Par exemple, si C contient k intervalles de
  même longueur, alors le nombre de permutations sera de (n/k)!^k au
  lieu de n!. Le rapport des deux nombres est d'environ k^n.

  Concrêtement, pour :
  - n=9 et k=3, on a 216 permutations au lieu de 362.880 (k^n=19.683)
  - n=12 et k=3, on a 13.824 permutations au lieu de 479.001.600 (k^n=531.441)

  Le dernier élément de C doit être égale à n (sentinelle), le premier
  étant omis car il vaut toujours 0. Donc C est un tableau avec au
  plus n éléments. Si C=NULL, alors il n'y a pas de contrainte
  particulière, ce qui est identique à poser C[0]=n.

  On se base sur l'algorithme classique appliqué sur les positions i,j
  de l'intervalle [a,b[ = [C[t-1],C[t][ :

  1. Trouver le plus grand index i∈[a,b-1[ tel que P[i] < P[i+1].
     S'il n'existe pas, c'est que P est la plus grande permutation.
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
    if(b==n) return 0; // alors on a fini d'examiner C
    a=b, b=C[++j]; // [a,b[=nouvel intervalle
  }

  // étape 2: on cherche le plus grand j∈[i+1,b[ tq P[i]<P[j]
  for(j=c=i+1;c<b;c++) if(P[i]<P[c]) j=c;

  // étape 3: échange P[i] et P[j]
  SWAP(P[i],P[j]);

  // étape 4: renverse P[i+1]...P[b-1]
  for(++i,--b;i<b;i++,b--) SWAP(P[i],P[b]);

  return 1;
}


int NextSet(int* S, int n, int k)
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
    for(;i<k;i++) S[i]=i;
    return 1;
  }

  while(i<k){
    s=++S[j=i++];
    if(i==k){ if(s<n) return 1; }
    else{ if(s<S[i]) return 1; }
    S[j]=j;
  }

  return 0;
}


int NextArrangement(int* S, int* P, int n, int k)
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
    for(i=0;i<k;i++) S[i]=P[i]=i;
    return 1;
  }
  if(!NextPermutation(P,k,NULL)) return NextSet(S,n,k);
  return 1;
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
  lorsque i>>√n*log(n). Donc on pourrait utiliser un seul random()
  pour déterminer à partir de quelle valeur de i on met tous les
  Z_i=0. Il est montré dans [AD15, pp. 22] qu'il est possible de faire
  O(√n) appels à random() pour générer tous les Z_i.

  Une méthode qui génère aussi une partition aléatoire, mais pas
  uniformément, consiste à tirer un tableau S aléatoire de taille n
  dont les valeurs sont entières et >=0 et dont la somme fait n ce qui
  peut se faire avec la ligne de code suivante: ALLOCZ(S,n,0);
  for(i=0;i<n;i++) S[randomu(n)]++;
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


int SetSearch(int u, int const* T, int n, int sort)
/*
  Cherche l'entier u dans le tableau T de taille n. Si u est dans T,
  on renvoie son indice sinon on renvoie -1. Si sort=1, alors on
  suppose T trié par ordre croissant et la recherche est dichotomique,
  sinon la recherche est linéaire.
*/
{
  if(sort){ // recherche dichotomique
    int *t=BSEARCH(&u,T,n,fcmp_int);
    return t? (int)(t-T) : -1;
  }
  // recherche linéaire
  int i;
  for(i=0;i<n;i++) if(u==T[i]) return i;
  return -1;
}


int Binom(int n, int k)
/*
  Calcule l'entier B={n choose k}.  L'algorithme utilisé ici est en
  O(k). Il n'utilise que des multiplications et divisions entières sur
  des entiers en O(B), sans aucun tableau.

  L'algorithme classique issu du Triangle de Pascal, qui lui est en
  O(n*k), utilise un espace en O(k) (tableaux d'entiers en O(B)). Par
  contre il n'utilise que des additions sur des entiers en O(B).

  Principe: B = n x (n-1) x ... x (n-k+1) / k x (k-1) x ... x 1

  On réecrit B en (((((n/1) x (n-1)) / 2) x (n-2)) / 3) ...
  c'est-à-dire en multipliant le plus grand numérateur et en divisant
  par le plus petit numérateur. Chaque terme est ainsi un certain
  binomial, et donc toujours un entier.

  Catalan(n) = Binom(2n,n)/(n+1). On peut aussi calculer ce nombre
  avec Catalan(0)=1 et Catalan(n) = (2*(2n-1)*Catalan(n-1)/(n+1).
*/
{
  int B,s,i;
  for(B=s=n,i=2;i<=k;i++) B=(B*(--s))/i;
  return B;
}


int *SortInt(int* T, int* R, int n, int a, int* m, int code)
/*
  Trie par ordre croissant un tableau T non NULL de taille n>0 dont
  les valeurs sont des entiers de [a,a+*m[ si m<>NULL. Sinon, les
  valeurs de T sont supposées être dans [a,a+n[. Pour simplifier le
  texte qui suit, je note m pour dire *m.

  La complexité en temps est O(n+m), ce qui est mieux que qsort(). Le
  tableau T n'est pas modifié. Le résultat est rangé dans le tableau R
  qui doit être de taille au moins n, et est aussi renvoyé par la
  fonction. Si R=NULL, alors R est alloué et retourné par la
  fonction. Pour être compétitif avec qsort() pour m=n il faut,
  théoriquement, n>32.

  L'opération de tri dépend de "code" qui est interprétée comme suit
  (la complexité est le nombre d'étapes dans les boucles "for"):

    v = valeur d'un élément de T, v dans [a,a+m[
    d = nombre de valeurs v distinctes de T, d dans [1,min(n,m)]
    e = indice du tableau T, e dans [0..n[
    i = indice du tableau R, i dans [0..n[
    r = rang dans un tableau, r dans [0..d[

  - code=SORT_FREQv: renvoie un tableau F[0..m[ de fréquence des
    valeurs de T, c'est-à-dire que F[i] est le nombre de fois où la
    valeur i+a apparaît dans T. Le tableau R n'est pas utilisé (et
    peut donc être NULL) et la variable m n'est pas
    modifiée. Complexité: m+n.

    Ex: T = [12 11 12 13 12 15 16 13]  avec n=8, a=10, m=7
        F = [0 1 3 2 0 1 1] de taille m

  - code=SORT_FREQe: renvoie dans R[0..n[ un tableau de fréquence des
    éléments de T, c'est-à-dire où R[e] est le nombre de fois où T[e]
    apparaît dans T. La variable m n'est pas modifiée. Complexité:
    m+2n.

    Ex: T = [12 11 12 13 12 15 16 13]  avec n=8, a=10, m=7
        R = [ 3  1  3  2  3  1  1  2] de taille n

  - code=SORT_INC ou SORT_DEC: renvoie dans R[0..n[ le tableau T trié
    par ordre croissant (ou décroissant). La variable m n'est pas
    modifiée. Complexité: 2m+2n.

    Ex: T = [12 11 12 13 12 15 16 13]  avec n=8, a=10, m=7
        R = [11 12 12 12 13 13 15 16] de taille n

  - code=SORT_INC_RANK ou SORT_DEC_RANK: renvoie dans R[0..n[ un
    tableau de rangs où R[e] est le rang r dans [0..d[ de l'élément
    T[e] dans la version triée dans l'ordre croissant (ou décroissant)
    de T. Le tableau R est modifié et on renvoie d dans m. Complexité:
    3m+2n.

    Ex: T = [12 11 12 13 12 15 16 13]  avec n=8, a=10, m=7
        R = [ 1  0  1  2  1  3  5  2] et m=5

  - code=SORT_INDEXi: renvoie dans R[0..n[ un tableau d'indices où
    R[i]=e est l'élément de T en position i dans la version triée par
    ordre croissant de T. Pour obtenir un tri de T il suffit de lister
    T[R[i]] pour i=0..n-1. La variable m n'est pas modifiée.
    Complexité: 2m+2n.

    Ex: T = [12 11 12 13 12 18 15 11]  avec n=8, a=10, m=9
        R = [ 1  7  0  2  4  3  6  5]

  - code=SORT_INDEXe: renvoie dans R[0..n[ un tableau d'indices où
    R[e] est la position de T[e] dans la version triée par ordre
    croissant de T. La variable m n'est pas modifiée. Complexité:
    2m+2n.

    Ex: T = [12 11 12 13 12 18 15 11]  avec n=8, a=10, m=9
        R = [ 2  0  3  5  4  7  6  1]
*/
{
  int i,r,t;
  int k=(m==NULL)? n:*m;

  // initialise F[0..m[
  NALLOCZ(int,F,k,0); // coût: m

  // calcule F[i]=fréquence de la valeur v=i+a dans T
  for(i=0;i<n;i++) F[T[i]-a]++; // coût: n

  if(code==SORT_FREQv) return F;

  // alloue R, si nécessaire
  if(R==NULL) ALLOC(R,n);

  if(code==SORT_FREQe){
    for(i=0;i<n;i++) R[i]=F[T[i]-a]; // coût: n
    free(F); return R;
  }

  if(code==SORT_INC){ // R=tableau T trié, ordre croissant
    for(i=r=0;i<k;i++) for(t=F[i];t>0;t--) R[r++]=i+a; // coût: m+n
    free(F); return R;
  }

  if(code==SORT_DEC){ // R=tableau T trié, ordre décroissant
    for(i=0,r=n;i<k;i++) for(t=F[i];t>0;t--) R[--r]=i+a; // coût: m+n
    free(F); return R;
  }

  /* calcule F[i]=nombre de valeurs de T qui sont < i+a.
     Ex:  T = [2 1 2 3 2 8 5]  avec n=7, m=9, a=0
          F = [0 0 1 4 5 5 6 6 6]
  */
  for(i=r=0;i<k;i++){ t=F[i]; F[i]=r; r += t; } // coût: m

  if(code==SORT_INDEXi){
  for(i=0;i<n;i++) R[F[T[i]-a]++]=i; // coût: n
    free(F); return R;
  }

  if(code==SORT_INDEXe){
    for(i=0;i<n;i++) R[i]=F[T[i]-a]++; // coût: n
    free(F); return R;
  }

  // pour SORT_INC_RANK ou SORT_DEC_RANK
  // calcule dans F[i] le rang dans [0,d[ du nb de valeurs < i+a

  for(t=r=-1,i=0;i<k;i++){ // coût: m
    if(F[i]!=t) { t=F[i]; r++; }
    F[i]=r;
  }
  if(m!=NULL) *m=r+1; // m=nb de valeurs différentes de T

  if(code==SORT_INC_RANK){
    for(i=0;i<n;i++) R[i]=F[T[i]-a]; // coût: n
    free(F); return R;
  }

  if(code==SORT_DEC_RANK){
    for(i=0;i<n;i++) R[i]=r-F[T[i]-a]; // coût: n
    free(F); return R;
  }

  free(F);
  free(R);
  FatalError(GGERR_INVALID_FUNCTION_CODE, "SortInt()");
  return NULL;
}


graph* Subdivision(graph* H, int n, int code)
/*
  Renvoie une subdivision G du graphe H. La subdivision dépend de la
  valeur du code. On renvoie une copie de H si H est sans arête.

  code=SUBDIV_UNIF: subdivision uniforme de chacune des arêtes en n
  nouveaux sommets.

  code=SUBDIV_RAND: la subdivision aura un total de n nouveaux sommets
  répartis aléatoirement parmi sur les arêtes de H.

  code=SUBDIV_RAND1: comme SUBDIV_RAND mais chaque arête aura au moins
  un nouveau sommet, il faut donc n>=H->m.
*/
{
  int const m=CountEdges(H); // calcule le nombre d'arêtes de H
  if(m<1) return clone_graph(H); // rien à faire

  int i,j,e,u,v,s,t;
  int* R;

  // Construit un tableau R tq R[i] soit le nombre de fois dontoù l'arête
  // i doit être subdivisée, i=0..m-1

  if(code==SUBDIV_UNIF){ // subdivisions uniformes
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
    if(code==SUBDIV_RAND)   t=n+m-1,s=1;
    if(code==SUBDIV_RAND1){ t=n, s=0; if(n<m) return clone_graph(H); }
    if(t<0) FatalError(GGERR_INVALID_VARIANT_NUM, GetCurInstrStr().s, code);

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


int free_pos(query* Q)
/*
  Routine permettant de libérer les tableaux Q->pos, SETT.xSeed, ...

  La fonction devrait toujours être exécutée dans une fonction
  d'adjacence avec Q->code=QUERY_END. Renvoie 0 si tout s'est bien
  passé, 1 sinon.
*/
{
  free(Q->pos), Q->pos=NULL;
  free(SETT.xSeed); free(SETT.ySeed);
  SETT.xSeed=SETT.ySeed=NULL;
  return 0;
}


int adjacency_rep(query* Q)
/*
  Fonction d'adjacence entre Q->i et Q->j commune à beaucoup de
  graphes. Elle est basée sur une k-orientation, chaque sommet u ayant
  une liste d'au plus k voisins stockés dans Q->rep[u][0..k[ où
  k=|Q->k|. Cette k-orientation peut comprendre des boucles et des
  arcs symétriques.

  Le résultat, renvoyé dans Q->a, dépend de Q->directed : si le graphe
  doit être non orienté (Q->directed faux), alors on fait un double
  test. La fonction modifie Q->a et renvoie toujours 0. On n'arrête le
  parcours de Q->rep[Q->i][t] que lorsque t=Q->k-1. Si Q->k<0, on
  arrête le parcours à la première valeur <0 rencontrée ou si
  t=|Q->k|-1.
*/
{
  bool const b=(Q->k<0);
  int const k=abs(Q->k);

  // cherche j dans rep[i]
  for(int t=0;t<k;t++){
    if(Q->rep[Q->i][t]<0){ if(b) break; }
    else if(Q->rep[Q->i][t]==Q->j) RET_a(1);
  }
  if(Q->directed) RET_a(0); // on s'arrête là si orienté

  // cherche i dans rep[j] si non orienté
  for(int t=0;t<k;t++){
    if(Q->rep[Q->j][t]<0){ if(b) break; }
    else if(Q->rep[Q->j][t]==Q->i) RET_a(1);
  }
  RET_a(0);
}

int graph_rep(query* Q)
/*
  Construit Q->G d'après la représentation implicite Q->rep, comme
  utilisée dans adjacency_rep(Q). Renvoie 0 si tout s'est bien passé
  et 1 si Q->G existait déjà (non NULL). On recopie essentiellement
  Q->rep[u] dans Q->G->L[u] en sautant les valeurs <0 (père non
  existant).
*/
{
  if(Q->G!=NULL) return 1; // il y a déjà un graphe

  bool const b=(Q->k<0);  // vrai si mode "-1"
  int const k=abs(Q->k); // taille de Q->rep[u]
  int const n=Q->n;      // nombre de sommets

  Q->G=new_graph(n);
  Q->G->sym=false; // les listes de G ne sont pas a priori symétriques

  for(int u=0;u<n;u++){ // pour chaque sommet
    // détermine le degré de u (d) et la taille de sa liste « rep » (c)
    int c,d;
    if(b){
      for(c=0; c<k && Q->rep[u][c]>=0; c++);
      d=c;
    }else{
      d=0;
      for(c=0; c<k; c++) if(Q->rep[u][c]>=0) d++;
    }
    Q->G->d[u]=d;

    // alloue G->L[u]
    ALLOC(Q->G->L[u],d);

    int i=0;
    for(int j=0;j<c;j++){
      int v=Q->rep[u][j]; // v=j-ième voisin ; les voisins <0 sont sautés
      if(v>=0) Q->G->L[u][i++]=v; // ajoute le voisin v
    }
  }

  return 0;
}

int free_rep(query* Q)
/*
  Routine permettant de libérer le tableau Q->rep. Renvoie 0 si tout
  s'est bien passé, 1 sinon.
*/
{
  free(Q->rep);
  Q->rep=NULL;
  Q->k=0;
  return 0;
}


void name_vector(string S, int const* R, int n, cstring sep, cstring par, int d, cstring f)
/*
  Écrit dans S le nom représenté par les n premiers entiers (en chiffres)
  du tableau R. Les nombres sont séparées par la chaîne "sep" (qui
  peut être vide pour signifier qu'il n'y a pas de séparation). Le mot
  est parenthésé par la chaîne "par" qui peut soit être vide soit
  avoir deux caractères: par[0]=parenthèse gauche (ouvrante),
  par[1]=parenthèse droite (fermante). Si d>0, les chiffres de R sont
  écrits dans le sens croissant des indices (vers la droite), sinon
  c'est dans le sens des indices décroissant (sens normal des
  nombres). La chaîne f indique le format d'affichage (avec printf) de
  l'entier R[i]. En général, il s'agit de "%d".

  Ex: R={3,6,1}, n=3, f="%d".
   si d=1, sep="," et par="{}" alors S="{3,6,1}"
   si d=1, sep="-" et par=""   alors S="3-6-1"
   si d=1, sep=""  et par=""   alors S="361"
   si d=0, sep=""  et par=""   alors S="163"
*/
{
  int i,b,c;
  int p=(par[0]!='\0')? 1:0; // p=0 ou 1=nombre de caractères écrits dans S

  if(d>0) c=1,i=0,b=n;
  else c=-1,i=n-1,b=-1;

  // parcourt R dans un sens ou l'autre
  S[0]='\0'; // vide la chaîne S
  while(i!=b){
    p+=sprintf(S+p,f,R[i]);
    if (p>NAMEMAX) FatalError(GGERR_VERTEX_NAME_OR_ID_TOO_BIG);
    i += c;
    if(i!=b) p+=sprintf(S+p,"%s",sep);
  }

  // met les parenthèses ?
  if(par[0]!='\0'){
    S[0]=par[0];
    S[p]=par[1];
    S[p+1]='\0';
  }
}

void name_base(string S, int u, int b, int n, cstring sep, cstring par, int d)
/*
  Comme name_vector(...,n,sep,par,d,"%d") sauf que S est l'écriture de
  l'entier u écrit en base b. Si n<=0, alors on calcule n comme étant
  le nombre chiffres pour écrire u en base b. Autrement dit, u sera
  écrit dans ce cas sur un nombre variable de chiffres.

  Ex: u=361, b=10 et d=0.
   si n=3, sep="," et par="{}" alors S="{3,6,1}"
   si n=4, sep="-" et par=""   alors S="0-3-6-1"
   si n=4, sep=""  et par=""   alors S="0361"
   si n=0, sep=""  et par=""   alors S="361"
*/
{
  if(b<2) return;
  int R[NAMEMAX],i=0;
  do R[i++]=u%b, u/=b; while(u>0); // écrit au moins un chiffre
  if(n<=0) n=i; // n=i=nombre chiffres écrits dans R
  else for(;i<n;i++) R[i]=0; // sinon remplit le reste avec des 0
  name_vector(S,R,n,sep,par,d,"%d");
}
