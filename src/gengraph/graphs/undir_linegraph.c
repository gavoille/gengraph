#include "common.h"
#include "../graph.h"
#include "../comput/misc.h"


int linegraph(query * Q)
/*
  Chaque sommet i possède 2 couleurs prises dans [0,k[. Les sommets i
  et j sont adjacents si une couleur de l'un est une couleur de
  l'autre.

  Q->param.i = { variant, n, k }
*/
{
  DeclareSlice(int);
  DeclareDynArr(int);
  struct optim {
    couple * colors; // colors[u].{i,j} : représentation des couleurs du sommet u
    Slice(int) * vertices; // vertices[i] : sommets portant la couleur i
  };

  int k = Q->param.i[2];

  switch (Q->code) {
  case QUERY_INIT: {
    SET_n(Q->param.i[1]);
    NALLOC(couple, colors, Q->n);
    NALLOC0(DynArr(int), vertices, k);
    for (int u = 0; u < Q->n; ++u) {
      colors[u].i = randomu_r(&Q->rng, k);
      colors[u].j = randomu_r(&Q->rng, k);
      dynarr_push(&vertices[colors[u].i], u);
      if (colors[u].i != colors[u].j) {
        dynarr_push(&vertices[colors[u].j], u);
      }
    }
    NALLOC(Slice(int), vertices_slices, k);
    for (int i = 0; i < k; ++i){
      vertices_slices[i] = slice_on(int, vertices[i]);
    }
    free(vertices);
    INIT_OPTIM(.colors = colors, .vertices = vertices_slices);
    return 0;
  }

  case QUERY_ADJ: {
    struct optim * optim = Q->data;
    couple * colors = optim->colors;
    if (Q->param.i[0] == 1) { // mode orienté
      RET_a(colors[Q->i].j == colors[Q->j].i ? 1 : 0);
    } else if (Q->i == Q->j) {
      RET_a(colors[Q->i].i == colors[Q->i].j ? 1 : 0);
    } else if (colors[Q->i].i == colors[Q->i].j) {
      if (colors[Q->j].i == colors[Q->j].j) {
        RET_a(colors[Q->i].i == colors[Q->j].i ? 1 : 0);
      }
      RET_a(
        (colors[Q->i].i == colors[Q->j].i ? 1 : 0) +
        (colors[Q->i].i == colors[Q->j].j ? 1 : 0)
      );
    } else if (colors[Q->j].i == colors[Q->j].j) {
      RET_a(
        (colors[Q->i].i == colors[Q->j].i ? 1 : 0) +
        (colors[Q->i].j == colors[Q->j].i ? 1 : 0)
      );
    }
    RET_a(
      (colors[Q->i].i == colors[Q->j].i ? 1 : 0) +
      (colors[Q->i].i == colors[Q->j].j ? 1 : 0) +
      (colors[Q->i].j == colors[Q->j].i ? 1 : 0) +
      (colors[Q->i].j == colors[Q->j].j ? 1 : 0)
    );
  }

  case QUERY_LIST: {
    struct optim * optim = Q->data;
    // voisins par la couleur i et par la couleur j
    Slice(int) neighbIJ[2] = {
      optim->vertices[optim->colors[Q->i].i],
      optim->vertices[optim->colors[Q->i].j],
    };
    if (Q->param.i[0] == 1) {
      Q->d = neighbIJ[1].len;
      ALLOC(Q->L, Q->d);
      int const color = optim->colors[Q->i].j;
      int a = 0;
      for_slice (int, j, neighbIJ[1]) {
        if (optim->colors[j].i == color) {
          Q->L[a] = j;
          ++a;
        }
      }
      Q->d = a;
      REALLOC(Q->L, Q->d);
    } else {
      int colorCount = 2;
      Q->d = neighbIJ[0].len + neighbIJ[1].len - 2;
      if (optim->colors[Q->i].i == optim->colors[Q->i].j) {
        colorCount = 1;
        Q->d = neighbIJ[0].len;
      }
      ALLOC(Q->L, Q->d);
      int a = 0;
      for (int color = 0; color < colorCount; ++color) {
        for_slice (int, j, neighbIJ[color]) {
          if (j != Q->i || colorCount == 1) {
            Q->L[a] = j;
            ++a;
          }
        }
      }
    }
    return 0;
  }

  case QUERY_NAME: {
    struct optim * optim = Q->data;
    couple * colors = optim->colors;
    sprintf(Q->name, "(%d,%d)", colors[Q->i].i, colors[Q->i].j);
    return 0;
  }

  case QUERY_END:
    if (Q->data != NULL) {
      struct optim *optim = Q->data;
      free(optim->colors);
      for (int i = 0; i < k; ++i) {
        free(optim->vertices[i].data);
      }
      free(optim->vertices);
    }
    return 0;
  }

  return 1;
}
