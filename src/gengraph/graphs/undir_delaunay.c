#include "common.h"
#include "../xy.h"


/*
  Triangulation de Delaunay par l'algorithme de Bowyer-Watson.

  Les n points sont générés par InitXY(Q) (stockés dans Q->xy->pos).
  La triangulation est pré-calculée dans QUERY_INIT et stockée via
  NEW_REP(Q, n, mat) : mat[i][j] vaut 1 si l'arête (i,j) est dans la
  triangulation, 0 sinon. QUERY_ADJ consulte cette matrice en O(1).

  Complexité : O(n²) en temps (Bowyer-Watson naïf), O(n²) en mémoire.
*/


typedef struct {
  int a, b, c;       // indices des 3 sommets dans le tableau étendu
  double cx, cy, r2; // centre et rayon² du cercle circonscrit
  int dead;          // 1 si ce triangle a été supprimé
} BW_Triangle;

typedef struct {
  int u, v; // arête entre les sommets u et v
  int dead; // 1 si cette arête est intérieure (dupliquée)
} BW_Edge;


static int CircumCircle(point const pts[], int a, int b, int c,
  double * cx, double * cy, double * r2)
/*
  Calcule le centre (cx,cy) et le rayon au carré r2 du cercle
  circonscrit au triangle (pts[a], pts[b], pts[c]).

  Renvoie 0 si les trois points sont colinéaires, 1 sinon.
*/
{
  double const ax = pts[b].x - pts[a].x;
  double const ay = pts[b].y - pts[a].y;
  double const bx = pts[c].x - pts[a].x;
  double const by = pts[c].y - pts[a].y;
  double const D  = 2.0 * (ax * by - ay * bx);
  if (D > -1e-10 && D < 1e-10) return 0;
  double const aa = ax*ax + ay*ay;
  double const bb = bx*bx + by*by;
  double const ux = (by * aa - ay * bb) / D;
  double const uy = (ax * bb - bx * aa) / D;
  *cx = pts[a].x + ux;
  *cy = pts[a].y + uy;
  *r2 = ux*ux + uy*uy;
  return 1;
}


static void BowyerWatson(int n, point const pos[n], int mat[n][n])
/*
  Construit la triangulation de Delaunay des n points pos[].
  Résultat dans mat[n][n] : mat[i][j] = 1 si l'arête (i,j)
  appartient à la triangulation. Le tableau doit être initialisé
  à 0 par l'appelant (ce que NEW_REP garantit via calloc).
*/
{
  // super-triangle (sommets d'indices n, n+1, n+2)
  double xmin = pos[0].x, xmax = pos[0].x;
  double ymin = pos[0].y, ymax = pos[0].y;
  for (int i = 1; i < n; i++) {
    if (pos[i].x < xmin) xmin = pos[i].x;
    if (pos[i].x > xmax) xmax = pos[i].x;
    if (pos[i].y < ymin) ymin = pos[i].y;
    if (pos[i].y > ymax) ymax = pos[i].y;
  }
  double const dx = xmax - xmin;
  double const dy = ymax - ymin;
  double const delta = (dx > dy ? dx : dy) * 10. + 1.;

  NALLOC(point, pts, n + 3); // tableau étendu : n points réels + 3 super-sommets
  hm_memcpy(pts, pos, n);
  pts[n]   = make_point(xmin - delta,       ymin - delta    );
  pts[n+1] = make_point(xmin + 2.0*delta,   ymin - delta    );
  pts[n+2] = make_point(xmin + delta / 2.0, ymax + 2.0*delta);

  int const tmax = 4 * n + 16;
  NALLOC(BW_Triangle, T, tmax); // tableau de triangles
  int nt = 0;

  {
    double cx, cy, r2;
    CircumCircle(pts, n, n+1, n+2, &cx, &cy, &r2);
    T[nt++] = (BW_Triangle){ n, n+1, n+2, cx, cy, r2, 0 };
  }

  NALLOC(BW_Edge, poly, 3 * tmax); // tableau des arêtes du polygone frontière

  // insertion des points un par un
  for (int p = 0; p < n; p++) {
    double const px = pts[p].x;
    double const py = pts[p].y;
    int npoly = 0;

    // (a) trouver les triangles « mauvais » dont le cercle contient p
    for (int t = 0; t < nt; t++) {
      if (T[t].dead) continue;
      double const dx2 = px - T[t].cx;
      double const dy2 = py - T[t].cy;
      if (dx2*dx2 + dy2*dy2 < T[t].r2) {
        poly[npoly++] = (BW_Edge){ T[t].a, T[t].b, 0 };
        poly[npoly++] = (BW_Edge){ T[t].b, T[t].c, 0 };
        poly[npoly++] = (BW_Edge){ T[t].c, T[t].a, 0 };
        T[t].dead = 1;
      }
    }

    // (b) marquer les arêtes intérieures (apparaissant en double)
    for (int i = 0; i < npoly; i++) {
      if (poly[i].dead) continue;
      for (int j = i+1; j < npoly; j++) {
        if (poly[j].dead) continue;
        if ((poly[i].u == poly[j].u && poly[i].v == poly[j].v) ||
            (poly[i].u == poly[j].v && poly[i].v == poly[j].u)) {
          poly[i].dead = 1;
          poly[j].dead = 1;
        }
      }
    }

    // (c) re-trianguler avec p comme sommet commun
    for (int i = 0; i < npoly; i++) {
      if (poly[i].dead) continue;
      int slot = nt;
      for (int t = 0; t < nt; t++) {
        if (T[t].dead) { slot = t; break; }
      }
      if (slot == nt) nt++;

      double cx, cy, r2;
      if (CircumCircle(pts, p, poly[i].u, poly[i].v, &cx, &cy, &r2) && slot < tmax) {
        T[slot] = (BW_Triangle){ p, poly[i].u, poly[i].v, cx, cy, r2, 0 };
      }
    }
  }

  free(poly);

  // remplir la matrice d'adjacence finale
  for (int t = 0; t < nt; t++) {
    if (T[t].dead) continue;
    int const a = T[t].a;
    int const b = T[t].b;
    int const c = T[t].c;
    // ignorer les triangles touchant le super-triangle
    if (a >= n || b >= n || c >= n) continue;
    mat[a][b] = mat[b][a] = 1;
    mat[b][c] = mat[c][b] = 1;
    mat[a][c] = mat[c][a] = 1;
  }

  free(T);
  free(pts);
}


int td_delaunay(query *Q)
/*
  Triangulation de Delaunay de n points aléatoires.

  Pré-calcul complet dans QUERY_INIT via Bowyer-Watson.
  QUERY_ADJ consulte la matrice pré-calculée en O(1).
*/
{
  switch (Q->code) {

  case QUERY_INIT: {
    int const n = Q->param.i[0];
    /*
      Q->n DOIT être assigné avant NEW_REP car new_rep(Q->n, k)
      utilise Q->n pour dimensionner l'allocation.
    */
    SET_n(n);

    InitXY(Q);

    /*
      NEW_REP(Q, n, mat) :
        - alloue un rep_optim avec rep[Q->n * n] entiers (initialisés à 0)
        - stocke dans Q->data
        - déclare int (*mat)[n] pointant sur rep[0]
      On passe k=n pour avoir n colonnes → matrice carrée n×n.
    */
    NEW_REP(Q, n, mat);
    hm_memset(mat, 0, n);
    BowyerWatson(n, Q->xy->pos, mat);
    return 0;
  }

  case QUERY_ADJ: {
    REP_MATRIX(Q->data, mat);
    RET_a(mat[Q->i][Q->j]);
  }
  }

  return 1;
}
