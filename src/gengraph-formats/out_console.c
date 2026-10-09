#include "out.h"
#include "format.h"
#include <gengraph/xy.h>


static void ComputeNextEdgePos(int v1X, int v1Y, int v2X, int v2Y, int x, int y, int * restrict nextX, int * restrict nextY)
{
  *nextX = x + (v2X > v1X ? 1 : -1);
  *nextY = y + (v2Y > v1Y ? 1 : -1);
  if (v1X == v2X) {
    *nextX = x;
    if (v1Y == v2Y) {
      *nextY = y;
    }
  } else if (v1Y == v2Y) {
    *nextY = y;
  } else {
    int nextX0 = v1X + (*nextY - v1Y) * (v2X - v1X) / (v2Y - v1Y),
      nextY0 = v1Y + (*nextX - v1X) * (v2Y - v1Y) / (v2X - v1X),
      nextY1 = v1Y + (nextX0 - v1X) * (v2Y - v1Y) / (v2X - v1X);
    if (abs(nextY0 - y) > 1 || (nextY1 < y && *nextY > y) || (nextY1 > y && *nextY < y)) {
      *nextX = nextX0;
    } else {
      *nextY = nextY0;
    }
  }
}

static void AddConsoleEdge(int nbCols, int nbRows, char eChars[nbCols + 1][nbRows + 1], rectangle bbox, point pos1, point pos2)
{
  double const boxW = bbox.xMax - bbox.xMin,
    boxH = bbox.yMax - bbox.yMin;
  int const v1X = round((pos1.x - bbox.xMin) * nbCols / boxW),
    v1Y = round((pos1.y - bbox.yMin) * nbRows / boxH),
    v2X = round((pos2.x - bbox.xMin) * nbCols / boxW),
    v2Y = round((pos2.y - bbox.yMin) * nbRows / boxH);
  int prevX = v1X, prevY = v1Y, x, y, nextX, nextY;
  ComputeNextEdgePos(v1X, v1Y, v2X, v2Y, prevX, prevY, &x, &y);
  while (x != v2X || y != v2Y) {
    ComputeNextEdgePos(v1X, v1Y, v2X, v2Y, x, y, &nextX, &nextY);
    if (prevY == y || y == nextY) {
      eChars[x][y] = '-';
    } else if (prevX == x || x == nextX) {
      eChars[x][y] = '|';
    } else if ((prevX - x > 0 && prevY - y > 0) || (x - nextX > 0 && y - nextY > 0) ||
        (prevX - x < 0 && prevY - y < 0) || (x - nextX < 0 && y - nextY < 0)) {
      eChars[x][y] = '/';
    } else {
      eChars[x][y] = '\\';
    }
    prevX = x;
    prevY = y;
    x = nextX;
    y = nextY;
  }
}


void OutConsole(HM_OStream * stream, query * Q)
{
  if (Q->xy == NULL) {
    FatalError(GGERR_NOT_GEOMETRIC_GRAPH, "-format console");
  }

  double const boxW = Q->xy->bbox.xMax - Q->xy->bbox.xMin,
    boxH = Q->xy->bbox.yMax - Q->xy->bbox.yMin;
  int const nbCols = FORMAT.consoleWidth,
    nbRows = FORMAT.consoleHeight;

  int vCounts[nbCols + 1][nbRows + 1];
  all_zero(vCounts);
  for_size (point, pos, Q->xy->pos, Q->n) {
    int vX = round((pos.x - Q->xy->bbox.xMin) * nbCols / boxW),
      vY = round((pos.y - Q->xy->bbox.yMin) * nbRows / boxH);
    ++vCounts[vX][vY];
  }

  char eChars[nbCols + 1][nbRows + 1];
  memset(eChars, ' ', sizeof(eChars));
  if (Q->fast) {
    query_edge_data qe_data = {};
    while (QueryEdge(Q, &qe_data)) {
      AddConsoleEdge(nbCols, nbRows, eChars, Q->xy->bbox, Q->xy->pos[Q->i], Q->xy->pos[Q->j]);
    }
  } else {
    for (int i = 0; i < Q->n; ++i) {
      for (int j = Q->directed ? 0 : i + 1; j < Q->n; ++j) {
        if (QueryAdj(Q, i, j) != 0) {
          AddConsoleEdge(nbCols, nbRows, eChars, Q->xy->bbox, Q->xy->pos[i], Q->xy->pos[j]);
        }
      }
    }
  }

  for (int row = nbRows; row >= 0; --row) {
    for (int col = 0; col <= nbCols; ++col) {
      if (vCounts[col][row] > 0) {
        if (vCounts[col][row] == 1) {
          hm_printf(stream, "o");
        } else if (vCounts[col][row] < 10) {
          hm_printf(stream, "%d", vCounts[col][row]);
        } else {
          hm_printf(stream, "+");
        }
      } else if (VIEW.border && eChars[col][row] == ' ') {
        if ((row == 0 || row == nbRows) && (col == 0 || col == nbCols)) {
          hm_printf(stream, "\33[94m+\33[0m");
        } else if (row == 0 || row == nbRows) {
          hm_printf(stream, "\33[94m-\33[0m");
        } else if (col == 0 || col == nbCols) {
          hm_printf(stream, "\33[94m|\33[0m");
        } else {
          hm_printf(stream, " ");
        }
      } else {
        hm_printf(stream, "%c", eChars[col][row]);
      }
    }
    hm_printf(stream, "\n");
  }
}
