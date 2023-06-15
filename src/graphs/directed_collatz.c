#include "common.h"
#include "../graph_adjacency.h"


int collatz(query* Q)
/*
  Graphe orienté contenant éventuellement des boucles.

  Entrées:
   param[0]=2k+1, k>=1
   param[1]=n, n<>0
   param[2+2i]=a_i, i=0..k-1
   param[3+2i]=b_i, i=0..k-1

  Sorties:
   rep[u]=successeur du sommet u
   wrap[u]=valeur du sommet u

  Le successeur d'un sommet u de valeur x est défini par la
  transformation C(x) = (a_i*x+b_i)/k où i=x%k. On souhaite calculer
  l'image itérée par C de tous les entiers x=1..|n|. On s'arrête
  lorsque tous les entiers générés ont un successeur déjà calculé.
  Comme le processus pourrait ne pas s'arêter, on s'arrête si le
  nombre d'entiers générés dépassent n^2.

  Le principe, pour n<0 (mode "volume"), est de maintenir une liste
  (une file implémentée par une paire de tableaux extensibles avec une
  stratégie doublante) des sommets avec valeur (tableau wrap) et
  successeur (tableau succ). Au départ on a wrap[u]=u+1 pour u=0..n-1
  en laissant succ[u] indéterminé à -1. Puis pour chacun des sommets u
  de wrap on calcule w=C(wrap[u]). Si w est déjà dans wrap, disons
  w=wrap[v], on pose simplement succ[u]=v. Sinon, on ajoute un nouveau
  sommet à wrap qui sera à traiter.

  Le principe est similaire pour n>0 (mode "intervalle"). La
  différence est que la liste est initialisée avec la valeur 1 et la
  transformation inverse C⁻¹(x) est considérée. On cherche donc les
  images inverses, si elles existent, pour chaque i=0..k-1. Il faut
  que k*x-b_i soit divisible par a_i sinon l'image inverse n'existe
  pas. On s'arrête lorsque les n premiers sommets ont été créés.
*/
{
  switch(Q->code){

  case QUERY_NAME:
    name_base(Q->name,Q->wrap[Q->i],10,0,"","",0);
    return 0;

  case QUERY_END:
    free(Q->wrap); Q->wrap=NULL;
    free_graph(Q->G); Q->G=NULL;
    return free_rep(Q);

  case QUERY_ADJ:
    return adjacency_rep(Q);

  case QUERY_GRAPH:
    return graph_rep(Q);

  case QUERY_INIT:
    Q->k=1; // pour adjacency_rep()
    int u=Q->param[0]; // il faut u impair >= 3
    if((u<3)||((u&1)==0)) FatalError(GGERR_INVALID_PARAMETER); // paramètre incorrect
    int const k=(u>>1); // k=nombre de paramètres a_i,b_i
    int n=Q->param[1],b=(n>=0),i,t,tmax,s,w,m;
    if(n==0) RET_n(0); // graphe vide

    // b = 1 ssi mode "volume", 0 si mode "intervalle"
    // t = taille courante des tableaux extensibles (wrap et succ)
    // tmax = taille maximale des tableaux
    // s = nombre de valeurs dans wrap

    if(b){
      s=1;
      t=tmax=n;
      for(i=0;i<k;i++) // vérifie que les a_i sont tous non-nuls
        if(Q->param[2+(i<<1)]==0) FatalError(GGERR_INVALID_PARAMETER); // paramètre incorrect
      for(i=0;i<k;i++) // vérifie que aᵢ·i + bᵢ ≡ 0 (mod k) pour tous les i
        if((Q->param[2+(i<<1)]*i+Q->param[3+(i<<1)])%k) FatalError(GGERR_NONINJECTIVE_REL_C);
    }else{
      s=-n;
      t=s<<1; // taille de wrap = 2|n| au départ
      tmax=n*n; // taille max = n^2
    }

    NALLOC(int,wrap,t); // wrap[u]=valeur du sommet u
    NALLOC(int,succ,t); // succ[u]=sommet successeur du sommet u
    // initialisation des s premières valeurs pour wrap et succ
    for(u=0;u<s;u++) wrap[u]=u+1, succ[u]=-1;

    n=i=0; // n = sommet courant de wrap à traiter, n∈[0,s[
    while(n<s){ // reste-t'il des sommets à traiter ?
      m=n; // copie du sommet courant n qui va être incrémenté

      // détermine la valeur w et incrémente n si nécessaire
      if(b){
        w=k*wrap[n]-Q->param[3+(i<<1)]; // w=k*x-b_i
        u=Q->param[2+(i<<1)]; // u=a_i
        i++; if(i==k) i=0, n++; // prochains coefficients et/ou prochain n
        if(w%u) continue; // si a_i ne divise pas w
        w /= u; // si oui, on divise, w = valeur du prédécesseur de n
      }else{
        i=(wrap[n]%k)<<1;
        w=(Q->param[2+i]*wrap[n]+Q->param[3+i])/k; // w = valeur du successeur de n
        n++;
      }
      if(w<=0) continue; // on saute les valeurs négatives (out of range)
      for(u=0;(u<s)&&(w!=wrap[u]);u++); // cherche w dans wrap[0..s[, u=position
      if(u==s){ // w n'est pas dans wrap -> ajoûte le sommet u à wrap
        if(s==tmax) break; // nombre max de sommets attend
        if(s==t){ // s=taille de wrap -> double wrap (et succ)
          t <<= 1;
          REALLOC(wrap,t);
          REALLOC(succ,t);
        }
        wrap[s]=w;  // initialise la valeur du nouveau sommet
        succ[s]=-1; // initialise son successeur (par défaut aucun)
        s++; // un sommet de plus dans wrap
      }
      // w est en position u dans wrap
      if(b) succ[u]=m; // le prédécesseur de n est u
      else succ[m]=u;  // le successeur de n est u
    }

    n=s; // n=nombre de sommets du graphe
    SET_n(n); // fixe le nombre de sommets du graphe
    ALLOC2(Q->rep,n,1);
    for(u=0;u<n;u++) Q->rep[u][0]=succ[u];
    free(succ);
    REALLOC(wrap,n);
    free(Q->wrap);
    Q->wrap=wrap; // pour calculer Q->name
    return 0;
  }

  return 1;
}
