#include "common.h"
#include "../xy.h"
#include "../algos/algos.h"
#include "gengraph/graph.h"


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
      parcours de Q->rep[Q->i][t] que lorsque t=k-1. Si k<0, on
      arrête le parcours à la première valeur <0 rencontrée ou si
      t=|k|-1.
    */
    REP_MATRIX(optim, rep);
    bool const b=(optim->k<0);
    int const k=abs(optim->k);

    // cherche j dans rep[i]
    for(int t=0;t<k;t++){
      if(rep[Q->i][t]<0){ if(b) break; }
      else if(rep[Q->i][t]==Q->j) RET_a(true);
    }
    if(Q->directed) RET_a(false); // on s'arrête là si orienté

    // cherche i dans rep[j] si non orienté
    for(int t=0;t<k;t++){
      if(rep[Q->j][t]<0){ if(b) break; }
      else if(rep[Q->j][t]==Q->i) RET_a(true);
    }
    RET_a(false);
  }

  case QUERY_LIST: {
    if(Q->G==NULL) {
      /*
        Construit Q->G d'après la représentation. On recopie essentiellement
        rep[u] dans Q->G->L[u] en sautant les valeurs <0 (père non existant).
      */

      REP_MATRIX(optim, rep);
      bool const b=(optim->k<0);
      int const k=abs(optim->k);

      int const n=Q->n; // nombre de sommets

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

      if (!Q->directed) MakeGraphSym(Q->G);
    }

    // comme dans loaded
    Q->d = Q->G->d[Q->i];
    ALLOC(Q->L, Q->d);
    memcpy(Q->L, Q->G->L[Q->i], Q->d * sizeof(*Q->L));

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
      InitQuery(subQ);
    }
    return 0;

  case QUERY_GRAPH:
    return opaux_graph(Q);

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
    if (subQ->xy != NULL && Q->xy == NULL) {
      Q->xy = new_query_xy();
      Q->xy->type = XY_USER;
      ALLOC(Q->xy->pos, subQ->n);
      memcpy(Q->xy->pos, subQ->xy->pos, subQ->n * sizeof(*Q->xy->pos));
    }
    RET_n(subQ->n);

  case QUERY_ADJ:
    RET_a(QueryAdj(subQ, Q->i, Q->j));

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
/*
  Fonction demandant les graphes des sous-requêtes. On tente d'abord
  d'utiliser QUERY_LIST, puis QUERY_GRAPH qui est obsolète. À l'avenir,
  QUERY_LIST devrait être implanté dans tous les graphes.
*/
{
  for (int Qnum = 0; Qnum < Q->param.QLen; ++Qnum) {
    query * subQ = Q->param.Q[Qnum];

    if (subQ->G != NULL) continue; // graphe déjà présent

    subQ->G = new_graph(subQ->n);
    subQ->G->sym = !subQ->directed;
    memset(subQ->G->L, 0, subQ->G->n * sizeof(*subQ->G->L)); // pour le bon fonctionnement de free_graph()
    for (int i = 0; i < subQ->n; ++i) {
      if (QueryList(subQ, i) != 0) {
        free_graph(subQ->G), subQ->G = NULL;
        goto graph_fallback;
      }
      subQ->G->d[i] = subQ->d;
      subQ->G->L[i] = subQ->L;
    }
    continue;

  graph_fallback:
    QueryCall(subQ, GRAPH);
    if (subQ->G == NULL) { // erreur
      for (int Qnum2 = 0; Qnum2 < Qnum; ++Qnum2) {
        query * subQ2 = Q->param.Q[Qnum2];
        free_graph(subQ2->G), subQ2->G = NULL; // on désalloue les graphes précédents
      }
      return 1;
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
