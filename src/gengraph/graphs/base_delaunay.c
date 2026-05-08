#include "common.h"
#include "../util/math.h"
#include "../util/query.h"
#include "../xy.h"


/*
  Triangulation de Delaunay par l'algorithme de Bowyer-Watson.

  Les n points sont générés par InitXY(Q) (stockés dans Q->xy->pos).
  La triangulation est pré-calculée dans QUERY_INIT et stockée via
  NEW_REP(Q, n, mat) : mat[i][j] vaut 1 si l'arête (i,j) est dans la
  triangulation, 0 sinon. QUERY_ADJ consulte cette matrice en O(1).

  Complexité : O(n²) en temps (Bowyer-Watson naïf), O(n²) en mémoire.
*/


/* ------------------------------------------------------------------ */
/*  Structures internes à l'algorithme                                 */
/* ------------------------------------------------------------------ */

typedef struct {
  int    a, b, c;     /* indices des 3 sommets dans le tableau étendu */
  double cx, cy, r2;  /* centre et rayon² du cercle circonscrit       */
  int    dead;        /* 1 si ce triangle a été supprimé               */
} BW_Triangle;

typedef struct {
  int u, v;           /* arête entre les sommets u et v               */
  int dead;           /* 1 si cette arête est intérieure (dupliquée)  */
} BW_Edge;


/* ------------------------------------------------------------------ */
/*  Cercle circonscrit                                                 */
/* ------------------------------------------------------------------ */

static int circumcircle(point const *pts, int a, int b, int c,
                        double *cx, double *cy, double *r2)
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


/* ------------------------------------------------------------------ */
/*  Algorithme de Bowyer-Watson                                        */
/* ------------------------------------------------------------------ */

static void bowyer_watson(int n, point const *pos, int mat[n][n])
/*
  Construit la triangulation de Delaunay des n points pos[].
  Résultat dans mat[n][n] : mat[i][j] = 1 si l'arête (i,j)
  appartient à la triangulation. Le tableau doit être initialisé
  à 0 par l'appelant (ce que NEW_REP garantit via calloc).
*/
{
  /* ---- Super-triangle (sommets d'indices n, n+1, n+2) ---- */
  double xmin = pos[0].x, xmax = pos[0].x;
  double ymin = pos[0].y, ymax = pos[0].y;
  for (int i = 1; i < n; i++) {
    if (pos[i].x < xmin) xmin = pos[i].x;
    if (pos[i].x > xmax) xmax = pos[i].x;
    if (pos[i].y < ymin) ymin = pos[i].y;
    if (pos[i].y > ymax) ymax = pos[i].y;
  }
  double const dx    = xmax - xmin;
  double const dy    = ymax - ymin;
  double const delta = (dx > dy ? dx : dy) * 10.0 + 1.0;

  /* Tableau étendu : n points réels + 3 super-sommets */
  NALLOC(point, pts, n + 3);
  for (int i = 0; i < n; i++) pts[i] = pos[i];
  pts[n]   = (point){ xmin - delta,         ymin - delta     };
  pts[n+1] = (point){ xmin + 2.0*delta,     ymin - delta     };
  pts[n+2] = (point){ xmin + delta / 2.0,   ymax + 2.0*delta };

  /* ---- Tableau de triangles ---- */
  int const tmax = 4 * n + 16;
  NALLOC(BW_Triangle, T, tmax);
  int nt = 0;

  {
    double cx, cy, r2;
    circumcircle(pts, n, n+1, n+2, &cx, &cy, &r2);
    T[nt++] = (BW_Triangle){ n, n+1, n+2, cx, cy, r2, 0 };
  }

  /* ---- Tableau des arêtes du polygone frontière ---- */
  NALLOC(BW_Edge, poly, 3 * tmax);

  /* ---- Insertion des points un par un ---- */
  for (int p = 0; p < n; p++) {
    double const px = pts[p].x;
    double const py = pts[p].y;
    int npoly = 0;

    /* (a) Trouver les triangles "mauvais" dont le cercle contient p */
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

    /* (b) Marquer les arêtes intérieures (apparaissant en double) */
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

    /* (c) Re-trianguler avec p comme sommet commun */
    for (int i = 0; i < npoly; i++) {
      if (poly[i].dead) continue;
      int slot = nt;
      for (int t = 0; t < nt; t++) {
        if (T[t].dead) { slot = t; break; }
      }
      if (slot == nt) nt++;

      double cx, cy, r2;
      if (!circumcircle(pts, p, poly[i].u, poly[i].v, &cx, &cy, &r2))
        continue;
      T[slot] = (BW_Triangle){ p, poly[i].u, poly[i].v, cx, cy, r2, 0 };
    }
  }

  free(poly);

  /* ---- Remplir la matrice d'adjacence finale ---- */
  for (int t = 0; t < nt; t++) {
    if (T[t].dead) continue;
    int const a = T[t].a;
    int const b = T[t].b;
    int const c = T[t].c;
    /* Ignorer les triangles touchant le super-triangle */
    if (a >= n || b >= n || c >= n) continue;
    mat[a][b] = mat[b][a] = 1;
    mat[b][c] = mat[c][b] = 1;
    mat[a][c] = mat[c][a] = 1;
  }

  free(T);
  free(pts);
}


/* ------------------------------------------------------------------ */
/*  Fonction d'adjacence GenGraph                                      */
/* ------------------------------------------------------------------ */

int td_delaunay(query *Q)
/*
  Triangulation de Delaunay de n points aléatoires.
  Compatible avec toutes les options -xy (uniform, mesh, seed, ...).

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
    Q->n = n;
    TEST_n();

    InitXY(Q);

    /*
      NEW_REP(Q, n, mat) :
        - alloue un rep_optim avec rep[Q->n * n] entiers (initialisés à 0)
        - stocke dans Q->data
        - déclare int (*mat)[n] pointant sur rep[0]
      On passe k=n pour avoir n colonnes → matrice carrée n×n.
    */
    NEW_REP(Q, n, mat);
    memset(mat, 0, (size_t)n * n * sizeof(int));
    bowyer_watson(n, Q->xy->pos, mat);
    return 0;
  }

  case QUERY_ADJ: {
    int const n = Q->param.i[0];
    REP_MATRIX(Q->data, mat);
    (void)n;
    RET_a(mat[Q->i][Q->j]);
  }

  }
  return graphxyaux(Q);
}
