#include "common.h"
#include "../comput/misc.h"


int apollonian(query* Q)
/*
  Utilise rep pour la représentation implicite, rep[i][0..2]
  sont les 3 pères du sommet i. On pourrait factoriser avec polygon().
*/
{
  if(Q->code==QUERY_INIT){ // calcule Q->n et rep[i][0..2]
    Q->n=Q->param.i[0]; if(Q->n<4) RET_n(0); // il faut au moins 4 sommets
    int const n=Q->n-3, // n=nombre de sommets internes
      m=3*n+1; // nombre de sommets de l'arbre ternaire
    int *P=Dyck(&Q->rng,NULL,n,2,DYCK_KTREE); // arbre ternaire à n sommets internes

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

    NEW_REP(Q,3,rep);
    int u,p,c;

    /* calcule C[u]=numéro du centre du triangle ou 0 si feuille, pour
       tout noeud u de l'arbre */

    NALLOC(int,C,m);
    for(u=1;u<m;u++) C[u]=0,C[P[u]]=1; // par défaut u est une feuille, et son père non
    C[0]=c=3; // racine = centre 3
    for(u=1;u<m;u++) if(C[u]) C[u]=++c; // met le numéro de centre

    for(u=0;u<4;u++)   // pour le premier tirangle
      for(c=0;c<3;c++) // pour les 3 fils de chaque sommet du K_4
        rep[u][c]=(u+c+1)%4;

    /* on calcule le triangle rep[c], pour chaque centre c=3...N.
       rep[c][0..2] représente le triangle dont le centre est c */

    for(u=1;u<m;u++){ // on parcourt les noeuds de l'arbre
      c=C[u];
      if(c){ // si u est un noeud interne
        p=C[P[u]]; // p=centre du père de u dans l'arbre
        rep[c][0]=p; // un sommet du triangle est le centre
        rep[c][1]=rep[p][u%3]; // on en prend deux autres parmis le triangle du père
        rep[c][2]=rep[p][(u+1)%3]; // en fonction du numéro du fils -> u%3
      }
    }

    free(C);
    free(P);
    return 0;
  }

  return graphaux_rep(Q, Q->data);
}


int polygon(query* Q)
/*
  Utilise rep pour la représentation implicite. Chaque sommet u
  possède 2 pères: rep[u][0] et rep[u][1].

  La construction est similaire à apollonian(), avec un arbre binaire
  au lieu de ternaire, les K_3 remplaçant les K_4. On pourrait
  factoriser polygon() et apollonian() en passant en paramètre un
  booléen, via Q->param.i[2] par exemple: 0 pour polygon() et 1 pour
  apollonian(). Pas clair qu'on puisse encore généraliser cette
  construction où apollonian() et polygon() seraient des instances.
*/
{
  if(Q->code==QUERY_INIT){ // calcule Q->n et rep[i][0..1]
    Q->n=Q->param.i[0]; if(Q->n<3) RET_n(0);
    NEW_REP(Q,2,rep);
    int u,c,p;
    int const n=Q->n-2; // n=nombre de sommets internes de l'arbre binaire
    int const m=2*n+1; // m=nombre total de sommets de l'arbre
    int *T=Dyck(&Q->rng,NULL,n,1,DYCK_KTREE); // calcule un arbre binaire aléatoire T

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
       connecte c aux sommets v et rep[v][0] de G. Si u est un fils
       droit, on connecte c aux sommets v et rep[v][1]. La parité d'un
       noeud détermine s'il s'agit d'un fils droit ou gauche.

        T = [-,0,0,1,1,4,4] (= père dans l'arbre)
        C = [2,3,-,-,4,-,-] (= derniers sommets des triangles des noeuds
                               internes de l'arbre, "-" si c'est une feuille)
    */

    NALLOC(int,C,m);
    for(u=1;u<m;u++) C[u]=0,C[T[u]]=1; // par défaut u est une feuille, et son père non
    C[0]=c=2; // dernier sommet du triangle de la racine
    for(u=1;u<m;u++) if(C[u]) C[u]=++c; // met le numéro de centre

    rep[0][0]=rep[0][1]=-1;    // le sommet 0 n'a aucun père
    rep[1][0]=-1,rep[1][1]=0; // le sommet 1 a un seul père, 0
    rep[2][0]=0,rep[2][1]=1;  // le sommet 2 a pour pères 0 et 1

    for(u=1;u<m;u++){ // on parcourt les noeuds de l'arbre
      c=C[u];
      if(c){ // si u est un noeud interne
        p=C[T[u]]; // p=centre du père de u dans l'arbre
        rep[c][0]=p;
        rep[c][1]=rep[p][u%2];
      }
    }

    free(C);
    free(T);
    return 0;
  }

  return graphaux_rep(Q, Q->data);
}
