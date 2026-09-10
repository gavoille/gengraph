#include "common.h"
#include "../comput/math.h"
#include "../comput/sort.h"
#include "../comput/sets.h"


int behrend(query* Q)
/*
  Utilise i<j.
  Adjacence en O(log(p)).
*/
{
  int const p=Q->param.i[0];
  int const k=Q->param.i[1];
  int a,b,w,s,i;

  switch(Q->code){

  case QUERY_INIT:{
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

    // cherche a et b
    i=a=1,s=0,b=k+1; // NB: b=a*k+1, w=b^i, s=sum i*b^i=max{X}
    while(s<s0)
      if(i==a) a++, b+=k, w=1, i=s=0;
      else s+=i*w, w*=b, i++;

    a--, b-=k; // ici a et b vérifient 1),2),3)

    // crée l'ensemble X
    NALLOCZ(int,P,a,_i); // P = permutation sur [0,a[
    NALLOC(int, wrap,p); // wrap = ensemble X de taille <= p

    s=1; // s=indice courant de wrap, i=0 est réservé pour (a!)
    do{
      wrap[s]=0, w=1;
      for(i=0;i<a;++i) wrap[s]+=P[i]*w, w*=b;
      s++;
    }
    while(NextPermutation(P,a,NULL));
    free(P);
    REALLOC(wrap,s); // ici s=a!+1, s<=p
    wrap[0]=--s; // wrap[0]=s=|X|, wrap[1..s]=X

    // trie X pour test d'adjacence plus rapide, en log(s)
    QSORT(wrap+1,s,fcmp_int); // ordre croissant
    Q->data=wrap;
    return 0;
  }

  case QUERY_ADJ:{
    int *wrap=Q->data;
    int si=Q->i/p; // stable de i
    int sj=Q->j/p; // stable de j
    if(si==sj) RET_a(0); // pas adjacent
    a=Q->i%p; // rang de i dans son stable
    b=Q->j%p; // rang de j dans son stable
    if((si==0)&&(sj==k-1)){ swap(&a,&b); sj=1; } // NB: sj-si=1
    if(sj-si>1) RET_a(0); // pas adjacent
    // ici i-j ssi b=a+s mod p
    s=(b-a+p)%p;
    RET_a(BSEARCH(&s,wrap+1,wrap[0],fcmp_int)!=NULL? 1:0);
  }
  }
  return 1;
}
