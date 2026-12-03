#include "out.h"
#include "format.h"
#include <gengraph/xy.h>


static void ComputeNextEdgePos(int v1X, int v1Y, int v2X, int v2Y, int x, int y, int * restrict nextX, int * restrict nextY)
/*
  Détermine la position de la prochaine cellule où dessiner l'arête
  allant de v1 à v2. Le mouvement est de seulement 1 et jamais en
  diagonale.
*/
{
  *nextX = x + (v1X == v2X ? 0 : v2X > v1X ? 1 : -1);
  *nextY = y + (v1Y == v2Y ? 0 : v2Y > v1Y ? 1 : -1);
  if (v1X != v2X && v1Y != v2Y) {
    int w = v2X - v1X + (v2X > v1X ? 1 : -1),
      h = v2Y - v1Y + (v2Y > v1Y ? 1 : -1);
    int nextX0 = v1X + (*nextY - v1Y) * w / h,
      nextY0 = v1Y + (*nextX - v1X) * h / w,
      nextY1 = v1Y + (nextX0 - v1X) * h / w;
    if (abs(nextY0 - y) > 1 || (nextY1 < y && *nextY > y) || (nextY1 > y && *nextY < y)) {
      *nextX = nextX0;
    } else {
      *nextY = nextY0;
    }
  }
}

static void AddConsoleEdge(int nbCols, int nbRows, char eChars[nbCols][nbRows], rectangle bbox, point pos1, point pos2)
/* Effectue le dessin d'une arête entre pos1 et pos2, dans eChars. */
{
  double const boxW = bbox.xMax - bbox.xMin,
    boxH = bbox.yMax - bbox.yMin;
  int const v1X = round((pos1.x - bbox.xMin) * (nbCols - 1) / boxW),
    v1Y = round((pos1.y - bbox.yMin) * (nbRows - 1) / boxH),
    v2X = round((pos2.x - bbox.xMin) * (nbCols - 1) / boxW),
    v2Y = round((pos2.y - bbox.yMin) * (nbRows - 1) / boxH);
  int prevX = v1X, prevY = v1Y, x, y, nextX, nextY, nextX2, nextY2;
  ComputeNextEdgePos(v1X, v1Y, v2X, v2Y, prevX, prevY, &x, &y);
  while (x != v2X || y != v2Y) {
    ComputeNextEdgePos(v1X, v1Y, v2X, v2Y, x, y, &nextX, &nextY); // décale de 1 horizontalement ou verticalement
    ComputeNextEdgePos(v1X, v1Y, v2X, v2Y, nextX, nextY, &nextX2, &nextY2);
    if (nextX - x != nextX2 - nextX && nextY - y != nextY2 - nextY) {
      nextX = nextX2; // permet un décalage en diagonale
      nextY = nextY2;
    }
    char newChar = ' ';
    if (prevY == y || y == nextY) {
      newChar = '-';
    } else if (prevX == x || x == nextX) {
      newChar = '|';
    } else if ((prevX - x > 0 && prevY - y > 0) || (x - nextX > 0 && y - nextY > 0) ||
        (prevX - x < 0 && prevY - y < 0) || (x - nextX < 0 && y - nextY < 0)) {
      newChar = '/';
    } else {
      newChar = '\\';
    }
    eChars[x][y] = eChars[x][y] == ' ' || eChars[x][y] == newChar ? newChar : '*';
    prevX = x;
    prevY = y;
    x = nextX;
    y = nextY;
  }
}


void OutConsole(HM_OStream * stream, query * Q)
/*
  Affiche (généralement approximativement) un graphe géométrique en
  ASCII avec quelques codes ANSI, pour la console ou d'autres interfaces
  de caractères à police non proportionnelle.
*/
{
  if (Q->xy == NULL) {
    FatalError(GGERR_NOT_GEOMETRIC_GRAPH, "-format console");
  }

  double const boxW = Q->xy->bbox.xMax - Q->xy->bbox.xMin,
    boxH = Q->xy->bbox.yMax - Q->xy->bbox.yMin;
  int const nbCols = FORMAT.consoleWidth,
    nbRows = FORMAT.consoleHeight;

  int vCounts[nbCols][nbRows];
  all_zero(vCounts);
  for_size (point, pos, Q->xy->pos, Q->n) {
    int vX = round((pos.x - Q->xy->bbox.xMin) * (nbCols - 1) / boxW),
      vY = round((pos.y - Q->xy->bbox.yMin) * (nbRows - 1) / boxH);
    ++vCounts[vX][vY];
  }

  char eChars[nbCols][nbRows];
  memset(eChars, ' ', sizeof(eChars));
  if (Q->fast) {
    query_edge_data qeData = {};
    while (QueryEdge(Q, &qeData)) {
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

  double xScale, yScale;
  ComputePixelsScales(Q, 1., &xScale, &yScale);
  bool invertDiags = (xScale >= 0.) != (yScale >= 0.);
  for (int row = yScale >= 0. ? nbRows - 1 : 0; yScale >= 0. ? row >= 0 : row < nbRows; row += yScale >= 0. ? -1 : 1) {
    for (int col = xScale >= 0. ? 0 : nbCols - 1; xScale >= 0. ? col < nbCols : col >= 0; col += xScale >= 0. ? 1 : -1) {
      if (vCounts[col][row] > 0) {
        if (vCounts[col][row] == 1) {
          hm_printf(stream, "\33[1mo\33[0m");
        } else if (vCounts[col][row] < 10) {
          hm_printf(stream, "\33[1m%d\33[0m", vCounts[col][row]);
        } else {
          hm_printf(stream, "\33[1m+\33[0m");
        }
      } else if (VIEW.border && eChars[col][row] == ' ') {
        if ((row == 0 || row == nbRows - 1) && (col == 0 || col == nbCols - 1)) {
          hm_printf(stream, "\33[94m+\33[0m");
        } else if (row == 0 || row == nbRows - 1) {
          hm_printf(stream, "\33[94m-\33[0m");
        } else if (col == 0 || col == nbCols - 1) {
          hm_printf(stream, "\33[94m|\33[0m");
        } else {
          hm_printf(stream, " ");
        }
      } else {
        char crt = eChars[col][row];
        hm_printf(stream, "%c", invertDiags ? (crt == '/' ? '\\' : crt == '\\' ? '/' : crt) : crt);
      }
    }
    hm_printf(stream, "\n");
  }
}
