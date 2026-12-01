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


int cuniv2(query * Q)
{
  struct optim {
    int rowLen; // longueur des chemins haut/bas sans compter les répétitions ni le dernier sommet
    int fullRowLen, fullMidRowLen; // longueurs totales des chemins haut/bas et de la ligne du milieu sans compter les centraux
    int nbPatterns, nbCenterV;
    int * patternStart, // numéro du premier sommet d'un motif sur le premier chemin
      * patternIndex, // pour un sommet du premier chemin, le numéro du motif auquel il appartient
      * centerVCycle; // pour un sommet central, le numéro du cycle/motif auquel il appartient
    uint8_t * centerVEdges;
  };

  switch (Q->code) {
  case QUERY_INIT: {
    int const k = Q->param.i[0];

    // analyse de T : écriture des données des motifs
    int nbPatterns = strlen(Q->param.s[0]),
      rowLen = 0;
    NALLOC(int, patternStart, nbPatterns);
    for (int t = 0; t < nbPatterns; ++t) {
      char c = Q->param.s[0][t];
      if (c != '0' && c != '1') {
        FatalError(GGERR_INVALID_PARAMETER);
      }
      patternStart[t] = rowLen;
      rowLen += c == '1' ? 2 : 1;
    }

    NALLOC(int, patternIndex, rowLen);
    rowLen = 0;
    for (int t = 0; t < nbPatterns; ++t) {
      patternIndex[rowLen] = t;
      ++rowLen;
      if (Q->param.s[0][t] == '1') {
        patternIndex[rowLen] = t;
        ++rowLen;
      }
    }

    int fullRowLen = rowLen * k + 1,
      fullMidRowLen = nbPatterns * k + 1;

    // analyse de P : comptage du nombre de sommets au centre des cycles
    int nbCenterV = 0;
    bool startOfDesc = true;
    for (int t = 0; Q->param.s[1][t] != '\0'; ++t) {
      char c = Q->param.s[1][t];
      if (startOfDesc) {
        if (c != '-' && c != '+' && c != ',') {
          ++nbCenterV;
        }
        startOfDesc = false;
      }
      if (c == '+' || c == ',') {
        startOfDesc = true;
      }
    }
    if (startOfDesc) {
      ++nbCenterV;
    }

    // analyse de P : écriture des données des sommets centraux
    NALLOC0(int, nbCenterVPerCycle, nbPatterns);
    NALLOC(int, centerVCycle, nbCenterV);
    NALLOC0(uint8_t, centerVEdges, nbCenterV);
    int curCenterV = -1, curCycle = 0;
    startOfDesc = true;
    for (int t = 0; Q->param.s[1][t] != '\0'; ++t) {
      char c = Q->param.s[1][t], nextC = Q->param.s[1][t + 1];
      if (strchr(".-+,012345", c) == NULL || (!startOfDesc && c == '-') ||
          (startOfDesc && c == '-' && nextC != '+' && nextC != ',' && nextC != '\0')) {
        FatalError(GGERR_INVALID_PARAMETER);
      }
      if (startOfDesc) {
        if (strchr("-+,", c) == NULL) {
          ++curCenterV;
          ++nbCenterVPerCycle[curCycle];
          centerVCycle[curCenterV] = curCycle;
        }
        startOfDesc = false;
      }
      if ('0' <= c && c <= '5') {
        centerVEdges[curCenterV] |= 1 << (c - '0');
      } else if (c == '+') {
        startOfDesc = true;
      } else if (c == ',') {
        ++curCycle;
        startOfDesc = true;
      }
    }
    if (curCycle + 1 != nbPatterns) {
      FatalError(GGERR_INVALID_PARAMETER);
    }

    INIT_OPTIM(.rowLen = rowLen, .fullRowLen = fullRowLen, .fullMidRowLen = fullMidRowLen,
      .nbPatterns = nbPatterns, .nbCenterV = nbCenterV,
      .patternStart = patternStart, .patternIndex = patternIndex, .centerVCycle = centerVCycle, .centerVEdges = centerVEdges);

    Q->n = fullRowLen * 2 + fullMidRowLen + nbCenterV * k;

    UserXY(Q);

    int col = 0;
    hm_memset(Q->xy->pos, 0, Q->n);
    for (int i = 0; i < k; ++i) {
      for (int t = 0; t < nbPatterns; ++t) {
        int x = i * nbPatterns + t,
          midIndex = fullRowLen + fullRowLen + x;
        Q->xy->pos[col].x += x;
        Q->xy->pos[fullRowLen + col].x += x;
        Q->xy->pos[midIndex].x = x;
        Q->xy->pos[fullRowLen + col].y = 1.;
        Q->xy->pos[midIndex].y = .5;
        ++col;
        if (Q->param.s[0][t] == '1') {
          Q->xy->pos[col].x += x + 2. / 3.;
          Q->xy->pos[col + 1].x += 1. / 3.;
          Q->xy->pos[fullRowLen + col - 1].x -= 1. / 3.;
          Q->xy->pos[fullRowLen + col].x += x + 1. / 3.;
          Q->xy->pos[fullRowLen + col].y = 1.;
          ++col;
        }
      }
    }
    // la dernière colonne…
    int x = k * nbPatterns,
      midIndex = fullRowLen + fullRowLen + x;
    Q->xy->pos[col].x += x;
    Q->xy->pos[fullRowLen + col].x += x;
    Q->xy->pos[midIndex].x = x;
    Q->xy->pos[fullRowLen + col].y = 1.;
    Q->xy->pos[midIndex].y = .5;

    int const firstCenterV = fullRowLen * 2 + fullMidRowLen;
    int lastCycle = -1, firstOfCycle;
    for (int i = 0; i < k; ++i) {
      for (int j = 0; j < nbCenterV; ++j) {
        int cycle = centerVCycle[j];
        if (cycle != lastCycle) {
          lastCycle = cycle;
          firstOfCycle = j;
        }
        int fullCycle = cycle + i * nbPatterns,
          nbInCycle = nbCenterVPerCycle[cycle];
        double xShift = ((j - firstOfCycle) - (nbInCycle - 1) / 2.) / (nbInCycle + 1.) + .5;
        Q->xy->pos[firstCenterV + nbCenterV * i + j] = make_point(fullCycle + xShift, .5);
      }
    }

    free(nbCenterVPerCycle);

    return 0;
  }

  case QUERY_ADJ: {
    struct optim * optim = Q->data;
    int iRow = Q->i / optim->fullRowLen,
      iCol = Q->i % optim->fullRowLen,
      jRow = Q->j / optim->fullRowLen,
      jCol = Q->j % optim->fullRowLen,
      iCenterV = Q->i - (optim->fullRowLen * 2 + optim->fullMidRowLen),
      jCenterV = Q->j - (optim->fullRowLen * 2 + optim->fullMidRowLen);
    if (jRow < 2) {
      if (iRow == jRow && iCol + 1 == jCol) {
        RET_a(1);
      }
    } else if (iRow < 2 && jCenterV < 0) {
      int iRealCycle = optim->patternIndex[iCol % optim->rowLen], // sans répétition
        iCycle = optim->nbPatterns * (iCol / optim->rowLen) + iRealCycle; // avec répétition
      bool isWithNext = iRow == 0 && optim->patternStart[iRealCycle] != iCol % optim->rowLen; // chemin du haut, 2e sommet du motif
      if ((!isWithNext && iCycle == jCol) || (isWithNext && iCycle + 1 == jCol)) {
        RET_a(1);
      }
    } else if (iCenterV < 0 && jCenterV >= 0) {
      int iRealCycle = iRow < 2 ? optim->patternIndex[iCol % optim->rowLen] : iCol % optim->nbPatterns,
        jRealCenterV = jCenterV % optim->nbCenterV,
        jRealCycle = optim->centerVCycle[jRealCenterV],
        iCycle = iRow < 2 ? optim->nbPatterns * (iCol / optim->rowLen) + iRealCycle : iCol,
        jCycle = optim->nbPatterns * (jCenterV / optim->nbCenterV) + jRealCycle;
      bool jCycleIsSkewed = Q->param.s[0][jRealCycle] == '1',
        isSecond = iRow < 2 && optim->patternStart[iRealCycle] != iCol % optim->rowLen; // 2e sommet du motif sur chemin haut/bas
      if (iCycle == jCycle + 1) {
        int const vIndices[] = { 1, 3, 2 };
        int mask = 1 << vIndices[iRow];
        if (!isSecond && (iRow != 0 || !jCycleIsSkewed) && (optim->centerVEdges[jRealCenterV] & mask) == mask) {
          RET_a(1);
        }
      } else if (iCycle == jCycle) {
        int const vIndices1[] = { 0, 4, 5 }, vIndices2[] = { 1, 4 };
        int mask = 1 << (isSecond ? vIndices2 : vIndices1)[iRow];
        if ((iRow != 1 || !jCycleIsSkewed || isSecond) && (optim->centerVEdges[jRealCenterV] & mask) == mask) {
          RET_a(1);
        }
      }
    }
    RET_a(0);
  }

  case QUERY_END: {
    struct optim * optim = Q->data;
    free(optim->patternStart);
    free(optim->patternIndex);
    free(optim->centerVCycle);
    free(optim->centerVEdges);
  }
  }

  return 1;
}
