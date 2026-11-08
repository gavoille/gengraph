#include "common.h"
#include "../xy.h"


int cuniv(query * Q)
{
  struct optim {
    int len, rowLen, nbDiags;
    int * diagsPos;
  };

  switch (Q->code) {
  case QUERY_INIT: {
    int const k = Q->param.i[0];
    int len, nbDiags = 0;
    for (len = 0; Q->param.s[0][len] != '\0'; ++len) {
      if (Q->param.s[0][len] == '1') {
        ++nbDiags;
      } else if (Q->param.s[0][len] != '0') {
        FatalError(GGERR_INVALID_PARAMETER);
      }
    }
    int rowLen = len * k + 1;
    NALLOC(int, diagsPos, nbDiags);
    int diagIndex = 0;
    for (int i = 0; i < len; ++i) {
      if (Q->param.s[0][i] == '1') {
        diagsPos[diagIndex] = i;
        ++diagIndex;
      }
    }
    INIT_OPTIM(.len = len, .rowLen = rowLen, .nbDiags = nbDiags, .diagsPos = diagsPos);
    Q->n = rowLen * 3 + nbDiags * k;
    UserXY(Q);
    for (int i = 0; i < rowLen; ++i) {
      Q->xy->pos[i].x = Q->xy->pos[rowLen + i].x = Q->xy->pos[rowLen + rowLen + i].x = i;
      Q->xy->pos[i].y = 0.;
      Q->xy->pos[rowLen + i].y = .5;
      Q->xy->pos[rowLen + rowLen + i].y = 1.;
    }
    for (int i = 0; i < nbDiags; ++i) {
      for (int j = 0; j < k; ++j) {
        Q->xy->pos[rowLen * 3 + nbDiags * j + i] = make_point(diagsPos[i] + len * j + .5, .5);
      }
    }
    return 0;
  }

  case QUERY_ADJ: {
    struct optim * optim = Q->data;
    int iRow = Q->i / optim->rowLen,
      iCol = Q->i % optim->rowLen,
      jRow = Q->j / optim->rowLen,
      jCol = Q->j % optim->rowLen;
    if (jRow < 3) {
      if ((iRow == jRow && iRow != 1 && iCol + 1 == jCol) || (iRow + 1 == jRow && iCol == jCol)) {
        RET_a(1);
      }
    } else {
      jCol = optim->diagsPos[jCol % optim->nbDiags] + optim->len * (jCol / optim->nbDiags);
      if ((iRow == 0 && iCol == jCol) || (iRow == 2 && iCol == jCol + 1)) {
        RET_a(1);
      }
    }
    RET_a(0);
  }

  case QUERY_END: {
    struct optim * optim = Q->data;
    free(optim->diagsPos);
  }
  }

  return 1;
}
