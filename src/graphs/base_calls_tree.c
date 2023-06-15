#include "common.h"
#include "../graph_adjacency.h"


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


int tree_fibo_rec(query* Q, int code, int n)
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


int tree_fibo(query* Q)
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


int tree_part_rec(query* Q, int code, int n, int k)
// si Q->variant.i=0:
// p(n,k) = 1 si k=1,
//          p(n-1,k-1) si n<2k
//          p(n-1,k-1)+p(n-k,k) sinon
// si Q->variant.i=1:
// p(n,k) = 0 si n<k,
//          1 si k=n ou k=1
//          p(n-1,k-1)+p(n-k,k) sinon
{
  static int index; // compteur de sommet, indice libre
  if(code<0){ index=0; return code; } // initialisation du compteur
  int root=index++; // indice de la racine, puis 1 sommet de plus
  int f1=0,f2=0;    // 1er et 2e fils non définis par défaut

  /////// parcours récursif de l'arbre //////////////////
  switch(Q->variant.i){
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


int tree_part(query* Q)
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
    if(Q->variant.i<0||Q->variant.i>1) FatalError(GGERR_INVALID_VARIANT_NUM, "-variant", Q->variant.i);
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


int tree_binom_rec(query* Q, int code, int n, int k)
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


int tree_binom(query* Q)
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
    if(Q->variant.i<0||Q->variant.i>1) FatalError(GGERR_INVALID_VARIANT_NUM, "-variant", Q->variant.i);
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
