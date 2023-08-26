#ifndef GENGRAPH_TREE_H
#define GENGRAPH_TREE_H


#include "../common.h"


/***** MODULE PAS ENCORE UTILISÉ *****/


/*
  Structure de données pour une forêt enracinée
  TODO : il vaut probablement mieux mettre les paramètres des sommets dans une sous-structure,
  et offrir une fonctionnalité pour obtenir le tableau qu'on veut.
*/
typedef struct {
  int n;       // nombre de sommets
  int nroot;   // nombre de racines, c'est-à-dire d'arbres de la forêt
  int *lroot;  // lroot[i]=i-ème racine de la forêt, i=0..nroot-1
  int *height; // height[i]=hauteur du i-ème arbre, i=0..nroot-1
  int *root;   // root[u]=racine de u (root[u]=u si u racine)
  int *parent; // parent[u]=parent de u, -1 si u racine
  int *nchild; // nchild[u]=nombre de fils de u
  int **child; // child[u][i]=i-ème fils de u, i=0..nchild[u]-1
  int *dfs;    // dfs[u]=ordre dfs de u (dfs[u]=i <=> order[i]=u)
  int *order;  // order[i]=u si u est le i-ème sommet dans le parcours pré-fixe
  int *post;   // post[i]=u si u est le i-ème sommet dans le parcours post-fixe
  int *weight; // weight[u]=nombre de descendents de u, u compris
  int *depth;  // depth[u]=profondeur de u dans son arbre
  int *light;  // light[u]=plus proche ancêtre (propre) léger de u, =-1 si u racine
  int *apex;   // apex[u]=premier sommet de la branche lourde de u
  int *heavy;  // heavy[u]=1 ssi l'arête entre u et son parent est lourde, =0 si u racine
} tree;


enum {
  TREE_PARENT_COPY = 0x0001, // duplique le tableau d'origine (sinon affecte le pointeur)

  TREE_NCHILD_FREE = 0x0002, // libère nchild[]
  TREE_CHILD_FREE  = 0x0004, // libère child[][]
  TREE_LROOT_FREE  = 0x0008, // libère lroot[]

  TREE_DFS         = 0x0010, // calcule dfs[]
  TREE_ORDER       = 0x0020, // calcule order[]
  TREE_DEPTH       = 0x0040, // calcule depth[]
  TREE_HEIGHT      = 0x0080, // calcule height[]
  TREE_POST        = 0x0100, // calcule post[]

  TREE_WEIGHT      = 0x0200, // calcule weight[]
  TREE_LIGHT       = 0x0400, // calcule light[]
  TREE_APEX        = 0x0800, // calcule apex[]
  TREE_HEAVY       = 0x1000, // calcule heavy[]
};


#endif
