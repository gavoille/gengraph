#include "query.h"


query *new_query(void)
{
  NALLOC(query, Q, 1);
  *Q = (query){
    .genProd = GENPROD_OUTPUT,
    .i = -1, .j = -1,
    .paramLen = PARMAX,
    .n = -1, .a = -1,
  };

  ALLOC(Q->param, PARMAX);
  ALLOC(Q->dparam, PARMAX);

  return Q;
}

query *clone_query(query const *Q)
/* Clone une requête (avant qu'elle ait commencé à être traitée). */
{
  NALLOC(query, Q2, 1);
  *Q2 = *Q;

  if (Q->pos != NULL) ALLOCZ(Q2->pos, Q2->n, Q->pos[_i]);

  ALLOC(Q2->param, Q2->paramLen);
  memcpy(Q2->param, Q->param, Q2->paramLen * sizeof(*Q2->param));
  ALLOC(Q2->dparam, PARMAX);
  memcpy(Q2->dparam, Q->dparam, PARMAX * sizeof(*Q2->dparam));

  if (Q->G != NULL) Q2->G = GraphCopy(Q->G);

  return Q2;
}

void free_query(query* Q)
{
  if (Q == NULL) return;
  free(Q->pos);
  free(Q->param);
  free(Q->dparam);
  free(Q->sparam);
  for (int i = 0; i < Q->QparamLen; ++i) free_query(Q->Qparam[i]);
  free(Q->Qparam);
  free_graph(Q->G);
  free(Q->data);
  free(Q);
}


void name_vector(string S, int const* R, int n, cstring sep, cstring par, int d, cstring f)
/*
  Écrit dans S le nom représenté par les n premiers entiers (chiffres)
  du tableau R. Les chiffres sont séparées par la chaîne "sep" (qui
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
  while(i<b){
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
