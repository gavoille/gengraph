#include "query.h"


int LoadXY(query* const Q, cstring file)
/*
  Remplit les tableaux Q->xpos et Q->ypos à partir d'un fichier
  (file), et renvoie le nombre de points lues. Le programme peut être
  amené à lire un point de trop (et des coordonnées vides) si le "n"
  du fichier est > aux nombres de points qu'il contient réellement et
  que le fichier contient un retour de ligne finale.
*/
{
  FILE *f=stdin;
  int n,i;

  if(strcmp(file,"-")) f=fopen(file,"r"); /* ouvre en lecture */
  if(f==NULL) Erreur(7);
  i=fscanf(f,"%i",&n); /* lit n */
  if((n<0)||(i<0)) n=0;
  ALLOC(Q->xpos,n);
  ALLOC(Q->ypos,n);
  for(i=0;(i<n)&&(!feof(f));i++){
    if(fscanf(f,"//%*[^\n]\n")>0) continue;
    fscanf(f,"%lf %lf",Q->xpos+i,Q->ypos+i);
  }
  fclose(f);
  return i; /* i=minimum entre n et le nb de valeurs lues */
}


query *new_query(void)
{
  NALLOC(query,Q,1);

  Q->error=0; // par défaut tout est ok
  Q->i=Q->j=-1;
  Q->n=-1;
  Q->a=-1;
  Q->directed=0;
  Q->loop=0;
  Q->not=0;
  Q->k=0;

  Q->rep=NULL;
  Q->xpos=Q->ypos=NULL;
  Q->sparam=NULL;
  Q->wrap=NULL;
  Q->adj=NULL;
  Q->G=NULL;
  VIDE(Q->name);

  ALLOC(Q->param,PARMAX);
  ALLOC(Q->dparam,PARMAX);

  return Q;
}


void free_query(query* const Q)
{
  if(Q==NULL) return;
  free(Q->param);
  free(Q->dparam);
  free(Q->sparam);
  free_graph(Q->G);
  free(Q);
  return;
}
