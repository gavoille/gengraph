#ifndef GENGRAPH_UTIL_H
#define GENGRAPH_UTIL_H


#include "common.h"


/*
  Renvoie l'entier ceil(x/y) lorsque x,y sont entiers et y<>0. Marche
  même pour les entiers négatifs.
*/

inline int iceil(int x, int y) { return x/y + (((x<0)^(y>0))&&(x%y)); }


/*
  Permute aléatoirement les n premiers éléments de T, et ceci
  indépendamment du type des éléments de T. Les paramètres sont
  évalués une seule fois comme une fonction inline.
*/
#define Permute(T,n)                            \
  do{                                           \
    int _i,_j,_n=(n);                           \
    for(_i=0;_i<_n;_i++){                       \
      _j=_i+randomu(_n-_i);                     \
      SWAP(T[_i],T[_j]);                        \
    }                                           \
  }while(0)


string my_asprintf(string format, ...);

int gsub(string s, cstring t, cstring r);


long randomu(long const k);


inline list *new_list(void)
/*
  Crée une nouvelle liste (qui est renvoyée) comprenant une seule
  cellule (sentinelle) avec le champ ->next=NULL. Le champ ->item
  est indéterminé.
*/
{
  NALLOC(list,L,1);
  L->next=NULL;
  return L;
}


inline list *Insert(list *p, int v, int t)
/*
  Écrit (v,t) dans l'élément (->item) de la liste chaînée pointée par
  p qui ne doit pas être NULL, puis crée une nouvelle cellule qui est
  chaînée à la suite de p. On renvoit la nouvelle cellule créée. C'est
  donc un ajoût en fin de liste.
*/
{
  *p = (list){ .item=v, .type=t, .next=new_list() /* nouvelle cellule vide */ };
  return p->next;
}


#endif
