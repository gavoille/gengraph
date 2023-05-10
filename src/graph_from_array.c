#ifdef GENGRAPH_COMMON_H


#include "graph_from_array.h"


int GraphFromArray(query* Q, const int* T)
/*
  Fonction d'adjacence générique permettant pour des graphes de petite
  taille et sans paramètre. Plutôt que d'utiliser une matrice ou une
  liste, c'est un tableau T qui définit les adjacences du graphe.

  En gros, GraphFromArray(Q,T) fait Q->a=1 ssi Q->i et Q->j se suivent
  dans le tableau T, c'est-à-dire s'il existe un indice k tel que
  T[k]=Q->i et T[k+1]=Q->j ou le contraire.  Cette fonction suppose
  que Q->i < Q->j. Les arêtes du graphe sont ainsi couvertes par des
  chemins éventuellement non élémentaires. La fonction renvoie
  toujours 0 si tout c'est bien passé et 1 sinon, comme une fonction
  d'ajacence standard.

  Les valeurs négatives du tableau ont des significations
  particulières (voir ci-dessous la signification des codes GFA_xxx).
  Le principe de l'algorithme de décodage est le suivant: on lit le
  tableau T progressivement valeur après valeur, et soit x le dernier
  sommet mémorisé, c'est-à-dire une valeur entière >=0. Si on lit une
  valeur y>=0 alors y est un sommet et le graphe possède l'arête
  x-y. On remplace alors x par y et on continue la lecture de T. Si
  y<0, c'est un code GFA_xxx et le comportement est alors spécifique
  comme décrit ci-dessous:

  GFA_END: fin du tableau et donc du graphe.

  GFA_CUT: fin d'une séquence. Le prochain sommet lu ne sera pas
     connecté au dernier sommet mémorisé du tableau. Sans ce code, la
     prochaine valeur >=0 lue est toujours connectée au dernier sommet
     mémorisé. En fait, toute valeur <0 qui n'est pas un des codes
     reconnus à le même effet que GFA_CUT.

  GFA_PATH: chemin de sommets consécutifs, "a,GFA_PATH,n" représente
      un chemin de n arêtes suivant le sommet a. C'est équivalent à
      "a,a+1,...,a+n,GFA_CUT".

  GFA_HAM: cycle Hamiltonien, équivalent à
  "0,GFA_PATH,Q->n-1,Q->n-1,0,GFA_CUT".

  GFA_STAR: étoile. La séquence "a,GFA_STAR,a_1,...,a_n,GFA_CUT"
      représente une étoile de centre a et de feuilles a_1,...,a_n.
      C'est équivalent à "a,a_1,a,a_2,a,...,a,a_n,GFA_CUT". On peut
      remplacer le GFA_CUT par n'importe qu'elle valeur négative qui
      peut ainsi être enchaînée.

  GFA_WHEEL: comme GFA_STAR, sauf qu'en plus les sommets a_i,a_{i+1}
      sont adjacents. Attention ! a_n et a_1 ne sont pas adjacents.

  Une bonne stratégie pour trouver un code assez court pour un graphe
  (c'est-à-dire un tableau T de petite taille) est de l'éplucher par
  degré maximum jusqu'à obtenir des chemins ou cycles (non forcément
  simples). Les sommets ainsi épluchés peuvent être codés par GFA_STAR
  ou GFA_WHEEL, les chemins et de cycles par GFA_PATH.

    Ex:        5-6-7
               |  /      -> code = 0,GFA_PATH,10,GFA_CUT,4,8,GFA_END
       0-1-2-3-4-8-9-10

  Les sommets isolés n'ont pas à être codés. Cependant, pour
  déterminer Q->n il est nécessaire que le plus grand sommet du graphe
  figure dans T. Si cela n'est pas le cas (c'est-à-dire que le sommet
  n-1 se trouve être un sommet isolé), on peut ajouter la séquence
  "n-1,GFA_CUT," par exemple en début du tableau T.
*/
{
  int const i=Q->i;
  int const j=Q->j;
  int k,a,n;
  switch(Q->code){

  case QUERY_INIT:
    for(k=n=0;T[k]!=GFA_END;k++) n=max(n,T[k]);
    RET_n(n+1);

  case QUERY_ADJ:
    for(k=0;;){
      switch(T[k]){

      case GFA_END:
        RET_a(0); /* adjacence non trouvée */

      case GFA_PATH:
        a=T[k-1];
        n=T[++k];
        if((a<=i)&&(i<a+n)&&(j==i+1)) RET_a(1); /* suppose que i<j */
        k++;
        continue;

      case GFA_HAM:
        if(j==i+1) RET_a(1); /* suppose que i<j */
        if((i==0)&&(j==(Q->n-1))) RET_a(1);
        k++;
        continue;

      case GFA_STAR:
        a=T[k-1];
        while(T[++k]>=0){
          if((i==a)&&(j==T[k])) RET_a(1);
          if((j==a)&&(i==T[k])) RET_a(1);
        }
        continue;

      case GFA_WHEEL:
        a=n=T[k-1];
        while(T[++k]>=0){
          if(((i==a)||(i==n))&&(j==T[k])) RET_a(1);
          if(((j==a)||(j==n))&&(i==T[k])) RET_a(1);
          n=T[k];
        }
        continue;

      default:
        /* ici T[k+1] existe car T[k]<>GFA_END. Si T[k]<0 alors cela
           aura le même effet que de lire GFA_CUT, à savoir le lien
           T[k]-T[k+1] est coupé puisque i et j sont >0. */
        if((i==T[k])&&(j==T[k+1])) RET_a(1);
        if((j==T[k])&&(i==T[k+1])) RET_a(1);
        k++;
        continue;
      }
    }
  }

  return 1;
}


extern inline int
  tutte(query* Q),
  icosahedron(query* Q),
  rdodecahedron(query* Q),
  herschel(query* Q),
  goldner_harary(query* Q),
  triplex(query* Q),
  jaws(query* Q),
  starfish(query* Q),
  fritsch(query* Q),
  soifer(query* Q),
  poussin(query* Q),
  errera(query* Q),
  kittell(query* Q),
  frucht(query* Q),
  moser(query* Q),
  markstrom(query* Q),
  robertson(query* Q),
  heawood4(query* Q),
  wiener_araya(query* Q),
  zamfirescu(query* Q),
  hatzel(query* Q),
  harborth(query* Q),
  doily(query* Q),
  cricket(query* Q),
  moth(query* Q),
  dart(query* Q),
  antenna(query* Q),
  suzuki(query* Q),
  bull(query* Q),
  hgraph(query* Q),
  rgraph(query* Q);


int const
  tutte_array[]={
    0,GFA_PATH,8,
    4,8,9,3,9,10,11,2,
    11,12,1,12,13,14,10,
    14,7,6,15,13,GFA_CUT,
    0,16,GFA_PATH,7,
    23,19,23,24,18,24,25,26,17,
    26,27,16,27,28,29,25,
    29,22,21,30,28,GFA_CUT,
    0,31,GFA_PATH,7,
    38,34,38,39,33,39,40,41,32,
    41,42,31,42,43,44,40,
    44,37,36,45,43,GFA_CUT,
    15,20,GFA_CUT,
    30,35,GFA_CUT,45,5,GFA_END},

  icosahedron_array[]={
    5,0,1,2,3,4,5,6,7,8,
    9,10,11,6,4,7,3,8,2,
    9,1,10,5,1,2,0,3,4,0,
    5,6,10,9,11,9,11,8,11,7,GFA_END},

  rdodecahedron_array[]={
    0,1,2,3,4,5,0,6,
    7,1,7,8,2,8,9,3,9,
    10,4,10,11,5,11,6,
    7,12,9,12,11,GFA_CUT,
    0,13,2,13,4,GFA_END},

  herschel_array[]={
    0,GFA_PATH,10,
    10,3,2,9,0,7,6,1,4,GFA_CUT,
    8,5,10,GFA_END},

  goldner_harary_array[]={
    0,1,2,0,3,4,1,5,6,7,2,8,3,
    1,6,2,3,9,6,10,1,9,2,10,GFA_CUT,
    4,9,5,GFA_CUT,
    8,9,7,GFA_END},


  /* proche d'un flower_snark 3 */
  triplex_array[]={
    0,GFA_PATH,8,8,0,
    9,GFA_STAR,0,3,6,GFA_CUT,
    10,GFA_STAR,1,4,7,GFA_CUT,
    11,GFA_STAR,2,5,8,GFA_END},

  jaws_array[]={
    0,GFA_PATH,15,15,0,5,6,7,2,1,16,14,15,10,
    9,8,13,12,17,3,4,18,11,10,9,19,6,
    19,18,GFA_CUT,16,17,GFA_END},


  /* proche d'un flower_snark 5 */
  starfish_array[]={
    0,1,2,3,4,0,GFA_CUT,
    5,6,7,8,9,5,GFA_CUT,
    10,11,12,13,14,10,GFA_CUT,
    15,GFA_STAR,0,5,10,GFA_CUT,
    16,GFA_STAR,1,6,11,GFA_CUT,
    17,GFA_STAR,2,7,12,GFA_CUT,
    18,GFA_STAR,3,8,13,GFA_CUT,
    19,GFA_STAR,4,9,14,GFA_END},

  fritsch_array[]={GFA_HAM,0,4,6,3,7,2,4,GFA_CUT,1,8,1,7,6,8,5,0,2,GFA_END},

  soifer_array[]={GFA_HAM,0,6,4,2,6,0,7,5,8,1,3,8,5,3,GFA_END},

  poussin_array[]={
    GFA_HAM,0,2,4,6,8,10,12,14,2,
    0,13,11,9,5,8,12,7,3,14,7,GFA_CUT,
    4,1,9,0,11,GFA_CUT,1,5,GFA_CUT,3,6,GFA_END},

  errera_array[]={
    0,GFA_STAR,10,9,5,15,11,16,GFA_CUT,
    1,GFA_STAR,6,16,12,13,4,7,GFA_CUT,
    2,GFA_WHEEL,6,7,8,9,10,GFA_CUT,
    3,GFA_WHEEL,11,12,13,14,15,11,GFA_CUT,
    4,GFA_STAR,7,8,5,14,13,GFA_CUT,
    5,GFA_STAR,8,9,14,15,GFA_CUT,
    16,GFA_STAR,6,11,12,10,GFA_END},

  kittell_array[]={
    0,GFA_PATH,22,
    10,12,14,5,13,11,3,10,2,9,1,6,0,
    5,16,6,17,7,1,8,22,20,18,7,GFA_CUT,
    5,15,21,14,22,9,12,GFA_CUT,
    9,14,GFA_CUT,18,8,20,GFA_CUT,
    19,GFA_STAR,15,16,17,21,GFA_CUT,
    2,0,3,0,4,13,4,11,GFA_END},

  frucht_array[]={GFA_HAM,0,4,5,3,2,7,6,8,9,11,10,1,GFA_END},

  moser_array[]={0,1,2,3,0,4,5,6,0,GFA_CUT,1,3,2,5,4,6,GFA_END},

  markstrom_array[]={
    8,0,GFA_PATH,12,5,13,GFA_PATH,7,
    3,21,22,23,0,23,1,2,21,22,18,GFA_CUT,
    15,20,14,13,4,GFA_CUT,
    6,12,7,GFA_CUT,17,19,GFA_CUT,
    9,11,10,16,GFA_END},

  robertson_array[]={GFA_HAM,0,4,8,13,17,2,6,10,14,0,
    1,9,16,5,12,1,GFA_CUT,3,11,18,7,15,3,GFA_END},

  heawood4_array[]={
    0,GFA_WHEEL,1,5,4,3,13,12,2,GFA_CUT,
    1,GFA_WHEEL,5,6,7,8,2,GFA_CUT,
    2,GFA_WHEEL,8,9,10,11,GFA_CUT,
    16,GFA_WHEEL,4,15,17,19,5,GFA_CUT,
    12,GFA_WHEEL,11,20,19,18,GFA_CUT,
    14,15,3,14,13,18,17,14,18,GFA_CUT,
    22,GFA_WHEEL,6,21,24,23,7,GFA_CUT,
    5,20,6,11,21,10,24,9,23,8,GFA_END},

  wiener_araya_array[]={
    0,GFA_STAR,1,4,12,15,GFA_CUT,
    1,GFA_PATH,39,
    41,GFA_STAR,20,23,36,GFA_CUT,
    18,36,35,16,17,1,2,19,GFA_CUT,
    3,21,22,5,4,8,7,26,27,9,10,29,28,39,25,24,6,GFA_CUT,
    8,12,11,31,32,13,14,34,33,37,38,23,GFA_CUT,
    30,40,33,GFA_END},

  zamfirescu_array[]={
    0,GFA_PATH,47,
    0,9,5,1,17,1,2,19,18,22,21,20,39,3,4,41,
    40,47,43,42,6,7,44,31,32,28,27,34,33,
    45,46,38,37,21,GFA_CUT,
    8,30,29,10,11,27,26,13,14,24,25,35,
    36,23,16,15,0,12,GFA_END},

  hatzel_array[]={
    0,GFA_PATH,55,
    46,30,31,11,12,8,7,26,27,9,10,29,28,
    47,48,44,45,38,39,43,56,52,51,23,22,
    5,6,24,25,50,49,56,GFA_CUT,
    8,4,0,12,13,32,33,37,36,40,41,42,53,
    54,20,21,3,2,19,18,55,41,GFA_CUT,
    14,34,35,16,17,1,0,15,GFA_END},

  harborth_array[]={
    0,GFA_PATH,19,GFA_CUT,19,
    0,20,1,21,2,22,3,23,4,24,5,
    25,6,26,7,27,8,28,9,29,10,
    30,11,31,12,32,13,33,14,34,15,
    35,16,36,17,37,18,38,19,39,0,
    39,38,40,41,37,36,35,42,41,43,
    44,45,21,20,45,43,40,39,GFA_CUT,
    46,44,22,23,24,46,25,26,27,
    47,48,28,29,48,49,47,46,GFA_CUT,
    50,49,51,30,31,51,50,32,33,34,
    42,50,GFA_END},

  doily_array[]={
    9,0,GFA_PATH,9,GFA_CUT,
    9,11,3,13,7,10,1,12,5,14,9,GFA_CUT,
    0,13,5,GFA_CUT,2,14,7,GFA_CUT,
    4,10,9,GFA_CUT,6,11,1,GFA_CUT,
    8,12,3,GFA_END},

  cricket_array[]={0,1,2,3,1,4,GFA_END},

  moth_array[]={0,1,2,3,4,1,5,1,3,GFA_END},

  dart_array[]={0,1,2,3,4,1,3,GFA_END},

  antenna_array[]={0,1,2,3,4,5,1,2,5,GFA_END},

  suzuki_array[]={
    0,GFA_WHEEL,1,2,3,4,5,6,7,8,GFA_CUT,
    8,2,4,6,8,
    1,3,5,7,1,
    5,6,10,1,9,
    4,3,9,10,7,
    8,10,5,9,2,
    GFA_END},

  bull_array[]={0,1,2,3,4,3,1,GFA_END},

  hgraph_array[]={0,1,2,3,GFA_CUT,4,1,2,5,GFA_END},

  rgraph_array[]={0,1,2,3,4,1,5,GFA_END};


#endif
