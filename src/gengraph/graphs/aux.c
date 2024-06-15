#include "common.h"
#include "../xy.h"


extern inline struct rep_optim * new_rep(int n, int k);

int graphaux_rep(query * Q, struct rep_optim * optim)
/*
  Fonction auxiliaire pour les graphes utilisant la struct rep_optim,
  c'est-à-dire la représentation par k-orientation. Chaque sommet u a une
  liste d'au plus k voisins stockés dans Q->rep[u][0..k[ où k=|Q->k|.
  Cette k-orientation peut comprendre des boucles et des arcs symétriques.

  L'objet de type struct rep_optim doit être alloué au tout début de Q->data.
*/
{
  switch (Q->code) {

  case QUERY_ADJ: {
    /*
      Le résultat (renvoyé dans Q->a) dépend de Q->directed : si le graphe
      doit être non orienté (Q->directed faux), alors on fait un double
      test. La fonction modifie Q->a et renvoie toujours 0. On n'arrête le
      parcours de Q->rep[Q->i][t] que lorsque t=Q->k-1. Si Q->k<0, on
      arrête le parcours à la première valeur <0 rencontrée ou si
      t=|Q->k|-1.
    */
    REP_MATRIX(optim, rep);
    bool const b=(optim->k<0);
    int const k=abs(optim->k);

    // cherche j dans rep[i]
    for(int t=0;t<k;t++){
      if(rep[Q->i][t]<0){ if(b) break; }
      else if(rep[Q->i][t]==Q->j) RET_a(1);
    }
    if(Q->directed) RET_a(0); // on s'arrête là si orienté

    // cherche i dans rep[j] si non orienté
    for(int t=0;t<k;t++){
      if(rep[Q->j][t]<0){ if(b) break; }
      else if(rep[Q->j][t]==Q->i) RET_a(1);
    }
    RET_a(0);
  }

  case QUERY_GRAPH: {
    /*
      Construit Q->G d'après la représentation. Renvoie 0 si tout s'est bien
      passé et 1 si Q->G existait déjà (non NULL). On recopie essentiellement
      rep[u] dans Q->G->L[u] en sautant les valeurs <0 (père non existant).
    */
    if(Q->G!=NULL) return 1; // il y a déjà un graphe

    REP_MATRIX(optim, rep);
    bool const b=(optim->k<0);
    int const k=abs(optim->k);

    int const n=Q->n;      // nombre de sommets

    Q->G=new_graph(n);
    Q->G->sym=false; // les listes de G ne sont pas a priori symétriques

    for(int u=0;u<n;u++){ // pour chaque sommet
      // détermine le degré de u (d) et la taille de sa liste « rep » (c)
      int c,d;
      if(b){
        for(c=0; c<k && rep[u][c]>=0; c++);
        d=c;
      }else{
        d=0;
        for(c=0; c<k; c++) if(rep[u][c]>=0) d++;
      }
      Q->G->d[u]=d;

      // alloue G->L[u]
      ALLOC(Q->G->L[u],d);

      int i=0;
      for(int j=0;j<c;j++){
        int v=rep[u][j]; // v=j-ième voisin ; les voisins <0 sont sautés
        if(v>=0) Q->G->L[u][i++]=v; // ajoute le voisin v
      }
    }

    return 0;
  }
  }

  return 1;
}


int graphxyaux(query * Q)
/* Fonction auxiliaire pour les graphes géométriques. */
{
  if (Q->code == QUERY_INIT) {
    SET_n(Q->param.i[0]);
    InitXY(Q);
    return 0;
  }
  return 1;
}


int opaux(query * Q)
/* Fonction auxiliaire pour les opérations (op). */
{
  switch (Q->code) {
  case QUERY_INIT: // initialise tous les sous-graphes
    for (int Qnum = 0; Qnum < Q->param.QLen; ++Qnum) {
      query * subQ = Q->param.Q[Qnum];
      subQ->directed = Q->directed;
      subQ->genMode = Q->genMode; // important si subQ contient une opération parmi certaines
      if (QueryCall(subQ, INIT) != 0 && subQ->error != GGERR_NOTHING) {
        Q->error = subQ->error; // récupère l'erreur
        return 1;
      }
    }
    return 0;

  case QUERY_GRAPH:
    for (int Qnum = 0; Qnum < Q->param.QLen; ++Qnum) {
      query * subQ = Q->param.Q[Qnum];
      QueryCall(subQ, GRAPH);
      if (subQ->G == NULL) {
        Q->error = subQ->error; // récupère l'erreur
        return 1;
      }
    }
    return 0;

  case QUERY_END:
    for (int Qnum = 0; Qnum < Q->param.QLen; ++Qnum) {
      QueryCall(Q->param.Q[Qnum], END);
    }
    return 0;
  }

  return 1;
}

int opaux_unary_samev(query * Q)
/* Fonction auxiliaire pour les opérations unaires ne modifiant pas les sommets. */
{
  query * subQ = Q->param.Q[0];

  switch (Q->code) {
  case QUERY_INIT:
    if (opaux(Q) != 0) return 1;
    RET_n(subQ->n);

  case QUERY_ADJ:
    subQ->i = Q->i, subQ->j = Q->j;
    QueryCall(subQ, ADJ);
    RET_a(subQ->a);

  case QUERY_NAME:
    subQ->i = Q->i;
    if (QueryCall(subQ, NAME) == 0) {
      strcpy(Q->name, subQ->name);
      return 0;
    }
    break;

  case QUERY_END:
    return opaux(Q);
  }

  return 1;
}

int opaux_graph(query * Q)
/* Fonction demandant les graphes des sous-requêtes. */
{
  for (int Qnum = 0; Qnum < Q->param.QLen; ++Qnum) {
    query * subQ = Q->param.Q[Qnum];
    if (QueryCall(subQ, GRAPH) != 0) {
      if (subQ->error != GGERR_NOTHING) {
        Q->error = subQ->error; // récupère l'erreur
        return 1;
      }
      FatalError(GGERR_NO_FAST_VARIANT, subQ->gType, subQ->gName);
    }
  }
  return 0;
}

void opaux_nomatrix_init(query * Q)
/*
  Fonction auxiliaire pour les opérations qui requièrent que les graphes des opérandes
  soient générés. Elle génère les graphes des sous-requêtes en utilisant le générateur.
*/
{
  for (int Qnum = 0; Qnum < Q->param.QLen; ++Qnum) {
    query * subQ = Q->param.Q[Qnum];
    subQ->directed = Q->directed;
    subQ->genMode = Q->genMode;
    MakeQueryLoaded(subQ);
  }
}
