#include "range.h"
#include "settings.h"


extern int CVALUE;


int ReadRange(cstring s, int *R)
/*
  Lit une chaîne de caractères décrivant un intervalle de valeurs
  entières, et renvoie dans le tableau d'entiers R les valeurs et les
  codes correspondant pour que la fonction InRange(x,R) puisse
  fonctionner. En quelque sorte cette fonction prépare la fonction
  InRange(). On ignore les caractères non reconnus (pas d'erreur). On
  renvoie le nombre d'opérations décodées, c'est-à-dire le nombre de
  valeurs écrites dans le tableau R, nombre qui est aussi écrit dans
  R[0].

  Ex: s="1,-3,5-7,>30,<50" (on interprète les "," comme des "ou")
  => R={12,R_EQ,1,R_EQ,-3,R_INT,5,7,R_SUP,30,R_INF,50} (12=taille(R))

  La valeur des codes d'opérations (R_EQ, R_INF, ...) est donnée par
  l'enum ci-dessus.
*/
{
  if(R==NULL) return 0;
  if(s==NULL){ R[0]=R_EQ; return 0; }

  int i,r,p,x,start,c;
  i=x=c=0;
  r=start=p=1;

  /* r=indice de R[] */
  /* i=indice de s[] */
  /* x=valeur entière lue */
  /* c=1 ssi le code d'opération a été détecté */
  /* start=1 ssi on va commencer à lire un entier */
  /* p=1 ou -1, signe de x */

  while(s[i]!='\0'){
    if(s[i]=='='){ R[r++]=R_EQ; c=start=p=1; }
    if(s[i]=='<'){ R[r++]=R_INF; c=start=p=1; }
    if(s[i]=='>'){ R[r++]=R_SUP; c=start=p=1; }
    if(s[i]=='-'){
      if(start) p=-p;
      else{ R[r++]=R_INT; R[r++]=x; c=start=p=1; }
    }
    if(s[i]=='t'){ x=R_TRUE; c=r=1; break; } /* t=true, pour avoir false faire "not" et "t" */
    if(s[i]=='p') SETT.pvalue=1; /* pas de code pour "p" */
    if(s[i]==','){
      if(c==0) R[r++]=R_EQ; /* code '=' par défaut */
      R[r++]=x; c=0; start=p=1;
    }
    if(('0'<=s[i])&&(s[i]<='9')){
      if(start) start=0;
      x=x*10+p*(s[i]-'0'); /* on lit x en base 10 en tenant compte du signe p */
    }
    if(start) x=0;
    i++;
  }

  if(SETT.pvalue==i){ x=R_TRUE;c=1; } /* si s="p", alors comme "t" */
  if(c==0) R[r++]=R_EQ;
  R[r++]=x; /* on ajoute le dernier opérande */
  R[0]=r;
  return r;
}


int InRange(int const x, const int* const R)
/*
  Détermine si x appartient aux valeurs décrites par le "range" R.
  R[0] est la taille de R, R[0] compris.
*/
{
  int i,n,t;
  n=R[t=0]; /* n=taille(R) */
  i=1; /* commence à lire R[1] */
  CVALUE=x;

  while(i<n){
    switch(R[i++]){ /* lit le code d'opération */
    case R_EQ  : t=(x==R[i++]); break;
    case R_INF : t=(x<R[i++]); break;
    case R_SUP : t=(x>R[i++]); break;
    case R_INT : t=((R[i]<=x)&&(x<=R[i+1])); i+=2; break;
    case R_TRUE: return 1;
    default: FatalError(16); /* ne devrait jamais se produire */
    }
    if(t) break;
  }
  return t;
}
