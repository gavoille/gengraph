#include "common.h"
#include "../util/misc.h"
#include "../xy.h"
#include <gengraph-cli/settings.h>


/*
  Pour le débuggage de wpsl(). Affiche tous les coins et les blocs et
  vérifie la cohérence.
*/
#define wpsl_DEBUG                                                      \
  do{                                                                   \
    int e,u,v,i,j,c1,c2,s0,s1;                                          \
    cstring s="/!\\ impossible /!\\";                                   \
    printf("COINS: %d\n",zn);                                           \
    for(u=e=0;u<zn;u++){                                                \
      printf("%d. (%d,%d) ",u,Z[u].d[0],Z[u].d[1]);                     \
      for(i=k=e=0;i<4;i++){                                             \
        if(Z[u].B[i]) printf("%d ",(int)(Z[u].B[i]-T));                 \
        else printf("N "),e++;                                          \
      }                                                                 \
      if(e==4) printf("%s\n",s);                                        \
      printf("\n");                                                     \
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
        if(e) printf("i=%d, j=%d, e=%d: %s\n",i,j,e,s);                 \
      }                                                                 \
    }                                                                   \
    printf("BLOCS: %d\n",tn);                                           \
    for(u=0;u<tn;u++){                                                  \
      printf("%d. sum=%lu ",u,T[u].sum);                                \
      printf("left=");                                                  \
      if(T[u].left) printf("%d ", (int)(T[u].left-T));                  \
      else printf("N ");                                                \
      printf("right=");                                                 \
      if(T[u].right) printf("%d ",(int)(T[u].right-T));                 \
      else printf("N ");                                                \
      for(i=0,e=1,j=1;i<4;i++,j=1-j){                                   \
        if(T[u].C[i]==NULL){ printf("N "),e=0;continue; }               \
        printf("(%d,%d) ",T[u].C[i]->d[0],T[u].C[i]->d[1]);             \
        c1=(i+1)&3, c2=(i+2)&3; if(i%3) SWAP(c1,c2);                    \
        e=e&&(T[u].C[c1]->d[j]<T[u].C[c2]->d[j]);                       \
        e=e&&(T[u].C[c1]->d[1-j]==T[u].C[c2]->d[1-j]);                  \
      }                                                                 \
      printf("\n");                                                     \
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


int wpsl(query* Q)
/*
  Utilise Q->rep[u][0..3] pour la représentation implicite: seulement
  deux pères pour le cas standard, et 4 pour le dual.

  Utilise un paramètre caché Q->param.i[3] permettant de gérer toutes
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
  (cf. le champ "sum"). En choisissant un entier aléatoire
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
    int const dx=Q->param.i[2]-1; // = largeur de la grille (en #cases)
    int const dy=Q->param.i[1]-1; // = hauteur de la grille (en #cases)
    int n=Q->param.i[0]; // = nombre d'étapes
    if((dx<1)||(dy<1)||(n<0)) FatalError(GGERR_INVALID_PARAMETER); // paramètre incorrect
    int const dual=((Q->param.i[3]&1)>0); // dual (=1) ou pas
    int const unif=((Q->param.i[3]&2)>0); // uniforme (=1) ou pas (surface)
    int const diss=((Q->param.i[3]&4)>0); // dissection (=1) ou pas (croix)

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

// largeur (i=0) ou hauteur (i=1) du bloc B
#define DELTA(i,B) ((B)->C[2]->d[i] - (B)->C[0]->d[i])
#define SURFACE(B) ((long)DELTA(0,B)*(long)DELTA(1,B))

    ////////////////////
    // répéter n fois //
    ////////////////////

    for(;n--;){

      DEBUG(PRINT(n);wpsl_DEBUG;PAUSE(););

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
        k=(by<2)||((bx>1)&&(unif?RANDbit():(int)randomu(bx+by)<bx)); // k = sens de la coupe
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
      // incidents côté B avec un certain bloc b[i']. Lorsqu'on
      // atteint c[i], on met à jour aussi les 2 blocs externes à B si
      // c[i] est nouveau. Après c[i], on continue la mise à jour mais
      // avec un autre bloc b[i"]. On n'a pas à mettre à jour les
      // coins min et max de B qui ont déjà été correctement
      // initialisés.

      int c1,c2,c3,b1,b2,i0,i1,i2,i3;
      // C[c1] = coin inférieur de B sur bord i
      // C[c2] = coin supérieur de B sur bord i
      // C[c3] = prochain coin sur bloc B[i2] sur bord i        j
      // B[i0] = bloc côté B sur bord i avant C                 ^          B
      // B[i1] = bloc adjacent à B sur bord i avant C        i3 │ i2    i0 │ i3
      // B[i2] = bloc adjacent à B sur bord i après C       B ──C──      ──C──> j
      // B[i3] = bloc côté B sur bord i après C              i0 │ i1    i1 │ i2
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
        if(RANDbit()){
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
          assert(b[1]->sum == BB.sum);
          b[0]->sum=b[1]->sum+SURFACE(b[1]);
          b[3]->sum=b[0]->sum+SURFACE(b[0]);
          b[2]->sum=b[3]->sum+SURFACE(b[3]);
        }
      }

    } // fin du répéter n fois ...

    DEBUG(printf("Fin:\n");wpsl_DEBUG;PAUSE(););

    ////////////////////////////////////////////////
    // ici les tableaux T et Z ont été construits //
    ////////////////////////////////////////////////

    // calcul de Q->rep[..]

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

         Adjacence pour le côté 0 du bloc B:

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
      ALLOCZ(Q->pos,Q->n,
        ((point){T[_i].C[0]->d[0]+T[_i].C[2]->d[0],T[_i].C[0]->d[1]+T[_i].C[2]->d[1]}));
      Q->k=4; // pour adjacency_rep()
      ALLOC2Z(Q->rep,Q->n,4,-1); // représentation implicite
      wpsl_bloc *Bu,*Bv; // Bu=B et Bv=B'
      int i1,i2,i3,i4;

#define ADJ ((i1<=i3 && i3<i2)||(i3<=i1 && i1<i4)) // i3∈[i1,i2[ ou i1∈[i3,i4[
#define CAS12 (i3<=i1 && i2<=i4)        // [i1,i2] inclus dans [i3,i4]
#define CAS3  (i1<i3 && i3<i2 && i2<i4) // [i1,i2] chevauche inférieurement [i3,i4]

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
      ALLOCZ(Q->pos,Q->n,((point){Z[_i].d[0],Z[_i].d[1]}));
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
