#include "common.h"
#include "../comput/math.h"
#include "../comput/sort.h"
#include "../xy.h"



bool SegmentsColinInters(point p1, point q1, point p2, point q2)
/*
  Renvoie vrai ssi les segments [p1,q1] et [p2,q2] sont colinéaires
  et s'intersectent.
*/
{
  if (!LinesParallel(p1, q1, p2, q2)) {
    return false;
  }

  double const dp2 = det(q1.x - p1.x, q1.y - p1.y, p2.x - p1.x, p2.y - p1.y); // p2 au-dessus de (p1q1) ?
  double const dq2 = det(q1.x - p1.x, q1.y - p1.y, q2.x - p1.x, q2.y - p1.y); // q2 au-dessus de (p1q1) ?
  double const dp1 = det(q2.x - p2.x, q2.y - p2.y, p1.x - p2.x, p1.y - p2.y); // p1 au-dessus de (p2q2) ?
  double const dq1 = det(q2.x - p2.x, q2.y - p2.y, q1.x - p2.x, q1.y - p2.y); // q1 au-dessus de (p2q2) ?

  // est-ce que C est dans [AB] ?
  #define IS_IN(C, A, B) \
    (min(A.x, B.x) <= C.x && C.x <= max(A.x, B.x) && min(A.y, B.y) <= C.y && C.y <= max(A.y, B.y))

  if (dp2 == 0 && IS_IN(p2, p1, q1)) return true; // p2 dans [p1q1]
  if (dq2 == 0 && IS_IN(q2, p1, q1)) return true; // q2 dans [p1q1]
  if (dp1 == 0 && IS_IN(p1, p2, q2)) return true; // p1 dans [p2q2]
  if (dq1 == 0 && IS_IN(q1, p2, q2)) return true; // q1 dans [p2q2]

  #undef IS_IN

  return false;
}


point GetLinesIntersection(point p1, point q1, point p2, point q2)
/*
  Retourne le point d'intersection de deux droites passant
  respectivement par (p1,q1) et (p2,q2), en supposant qu'elles
  ne sont pas parallèles.
*/
{
  point p2p1 = make_point(p1.x - p2.x, p1.y - p2.y), // vecteurs pour calculer les produits vectoriels
    p2q1 = make_point(q1.x - p2.x, q1.y - p2.y),
    p2q2 = make_point(q2.x - p2.x, q2.y - p2.y);
  double prod1 = p2p1.x * p2q2.y - p2p1.y * p2q2.x, // produits vectoriels par le troisième vecteur
    prod2 = p2q1.x * p2q2.y - p2q1.y * p2q2.x;
  return make_point(
    q1.x + (q1.x - p1.x) / (prod1 / prod2 - 1.),
    q1.y + (q1.y - p1.y) / (prod1 / prod2 - 1.),
  );
}


int mikado(query* Q)
{
  typedef struct { // données sur les sommets
    int seg[2], pos[2]; // numéro des deux segments, numéros sur les segments (si extrémité : pas de segment 2, -1)
  } vdata;

  struct optim {
    vdata * v;
    int * nbInters;
    int * intersections;
  };

  int const n = abs(Q->param.i[0]);
  bool const elimExtr = (Q->param.i[0]<0); // si on doit éliminer les extrémités
  int const m = (n + 1) * (n + 2) / 2 - 1; // nombre maximum de points

  switch (Q->code) {
  case QUERY_INIT: {

    int p = 2 * n; // p=nombre de points, n=nombre de segments
    // tirage de 2n points qui doit être valide : il ne faut pas deux
    // segments colinéaires s'intersectant et pas de segments vides.
    Q->n = p;
    gen_points: {
      InitXY(Q); // tirage des 2n points
      for (int i = 1; i < n; ++i) { // pour chaque paire {i,j} de segments
        point const A = Q->xy->pos[i * 2];
        point const B = Q->xy->pos[i * 2 + 1];
        if (A.x == B.x && A.y == B.y) goto gen_points; // pas de segment vide
        for (int j = 0; j < i; ++j) {
          point const C = Q->xy->pos[j * 2];
          point const D = Q->xy->pos[j * 2 + 1];
          if (SegmentsColinInters(A, B, C, D)) goto gen_points;
        }
      }
    }

    // ajout des intersections
    NALLOC(double, posOnSegment, m * 2); // pour chaque intersection, deux fractions représentant sa position sur les segments
    NALLOC0(int, nbInters, n); // pour chaque segment, le nombre d'intersections trouvées
    NALLOC2B(int, intersections, n, n - 1); // pour chaque segment, la liste des intersections trouvées
    NALLOC(vdata, v, m); // données sur les sommets
    REALLOC(Q->xy->pos, m);
    for (int i = 1; i < n; ++i) { // pour chaque paire {i,j} de segments
      point const A = Q->xy->pos[i * 2];
      point const B = Q->xy->pos[i * 2 + 1];
      for (int j = 0; j < i; ++j) {
        point const C = Q->xy->pos[j * 2];
        point const D = Q->xy->pos[j * 2 + 1];
        if (SegmentsInters(A, B, C, D)) {
          point E = GetLinesIntersection(A, B, C, D);
          Q->xy->pos[p] = E;
          v[p].seg[0] = i;
          posOnSegment[p] = A.x != B.x ? E.x / (B.x - A.x) : E.y / (B.y - A.y);
          v[p].seg[1] = j;
          posOnSegment[m + p] = C.x != D.x ? E.x / (D.x - C.x) : E.y / (D.y - C.y);
          intersections[i][nbInters[i]] = p;
          ++nbInters[i];
          intersections[j][nbInters[j]] = m + p; // on ajoute m pour reconnaitre que c'est le deuxième segment
          ++nbInters[j];
          ++p;
        }
      }
    }
    Q->n = p;

    // écriture de l'ordonnancement des points
    REALLOC(Q->xy->pos, p);
    REALLOC(v, p);
    for (int i = 0; i < n; ++i) {
      v[i * 2] = (vdata){ { i, -1 }, { 0, -1 } }; // premier sommet du segment
      v[i * 2 + 1] = (vdata){ { i, -1 }, { nbInters[i] + 1, -1 } }; // dernier sommet
      QSORT(intersections[i], nbInters[i], fcmp_tabdbl(posOnSegment));
      for (int j = 0; j < nbInters[i]; ++j) {
        int k = intersections[i][j] % m;
        if (intersections[i][j] < m) {
          v[k].pos[0] = j + 1;
        } else {
          v[k].pos[1] = j + 1;
        }
        intersections[i][j] = k;
        if (elimExtr) {
          intersections[i][j] -= 2 * n;
        }
      }
    }
    free(posOnSegment);

    if (elimExtr) {
      memmove(Q->xy->pos, Q->xy->pos + 2 * n, (p - 2 * n) * sizeof(*Q->xy->pos));
      memmove(v, v + 2 * n, (p - 2 * n) * sizeof(*v));
      p -= 2 * n;
      REALLOC(Q->xy->pos, p);
      REALLOC(v, p);
      Q->n = p;
    }

    INIT_OPTIM(.v = v, .nbInters = nbInters, .intersections = (int *)intersections);

    return 0;
  }

  case QUERY_ADJ: {
    struct optim * optim = Q->data;
    vdata v1 = optim->v[Q->i], v2 = optim->v[Q->j];
    if (v1.seg[0] == v2.seg[0]) RET_a(abs(v1.pos[0] - v2.pos[0]) == 1 ? 1 : 0);
    if (v1.seg[0] == v2.seg[1]) RET_a(abs(v1.pos[0] - v2.pos[1]) == 1 ? 1 : 0);
    if (v1.seg[1] == v2.seg[0]) RET_a(abs(v1.pos[1] - v2.pos[0]) == 1 ? 1 : 0);
    if (v1.seg[1] == v2.seg[1]) RET_a(abs(v1.pos[1] - v2.pos[1]) == 1 ? 1 : 0);
    RET_a(0);
  }

  case QUERY_LIST: {
    struct optim * optim = Q->data;
    int (* intersections)[n - 1] = (void *)optim->intersections;
    if (!elimExtr && Q->i < n * 2) { // sommet à une extrémité
      Q->d = 1;
      ALLOC(Q->L, 1);
      int segNum = Q->i / 2;
      if (optim->nbInters[segNum] == 0) { // pas d'intersection sur le segment
        Q->L[0] = Q->i + (Q->i % 2 == 0 ? 1 : -1); // on prend l'autre bout
      } else { // intersection sur le segment : on prend la première ou la dernière
        Q->L[0] = intersections[segNum][Q->i % 2 == 0 ? 0 : optim->nbInters[segNum] - 1];
      }
    } else { // sommet intersection
      Q->d = 0;
      ALLOC(Q->L, 4);
      for (int seg = 0; seg < 2; ++seg) {
        int segNum = optim->v[Q->i].seg[seg],
          pos = optim->v[Q->i].pos[seg];
        if (pos > 1) { // pas la première intersection
          Q->L[Q->d] = intersections[segNum][pos - 2];
          ++Q->d;
        } else if (!elimExtr) {
          Q->L[Q->d] = segNum * 2;
          ++Q->d;
        }
        if (pos < optim->nbInters[segNum]) { // pas la dernière intersection
          Q->L[Q->d] = intersections[segNum][pos];
          ++Q->d;
        } else if (!elimExtr) {
          Q->L[Q->d] = segNum * 2 + 1;
          ++Q->d;
        }
      }
      if (Q->d < 4) REALLOC(Q->L, Q->d);
    }
    return 0;
  }

  case QUERY_END: {
    struct optim * optim = Q->data;
    free(optim->v);
    free(optim->nbInters);
    free(optim->intersections);
  }
  }

  return 1;
}
