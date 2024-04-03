#include "algos.h"
#include "../util/misc.h"
#include "../conv.h"
#include <gengraph-cli/help.h>


graph * LineGraph(graph const * rootG)
/* Renvoie le graphe adjoint (line graph) d'un graphe, en O(n+m×d) avec d le degré sortant maximum. */
{
  assert(rootG != NULL);

  int nbEdges = 0; // on compte le nombre d'arcs
  NALLOC(struct { int nbEdges; int * edges; }, incident, rootG->n);
  for (int i = 0; i < rootG->n; ++i) {
    nbEdges += rootG->d[i];
    ALLOC(incident[i].edges, rootG->d[i]); // numéros des arcs sortants (ou non orientés) du sommet i
    incident[i].nbEdges = 0;
  }
  if (rootG->sym) { // on confond symétrie et absence d'orientation
    nbEdges /= 2;
  }
  NALLOC(couple, edges, nbEdges); // associe à chaque numéro d'arc ses extrémités
  int edgeNum = 0;
  for (int i = 0; i < rootG->n; ++i) {
    bool oddLoop = false; // dans le cas symétrique, on prend une boucle sur deux
    for (int neigh2 = 0; neigh2 < rootG->d[i]; ++neigh2) {
      int j = rootG->L[i][neigh2];
      if (!rootG->sym || i < j || (i == j && (oddLoop = !oddLoop))) {
        edges[edgeNum] = (couple){ i, j };
        assert(incident[i].nbEdges < rootG->d[i]);
        incident[i].edges[incident[i].nbEdges] = edgeNum;
        ++incident[i].nbEdges;
        if (rootG->sym) {
          assert(incident[j].nbEdges < rootG->d[j]);
          incident[j].edges[incident[j].nbEdges] = edgeNum;
          ++incident[j].nbEdges;
        }
        ++edgeNum;
      }
    }
  }
  assert(edgeNum == nbEdges); // on doit avoir cette égalité

  graph * lineG = new_graph(nbEdges);
  lineG->sym = rootG->sym;
  for (edgeNum = 0; edgeNum < nbEdges; ++edgeNum) {
    couple edge = edges[edgeNum];
    int skipSelf = lineG->sym ? (edge.i != edge.j ? 2 : 1) : 0;
    bool countBoth = skipSelf == 2;
    lineG->d[edgeNum] = 0;
    ALLOC(lineG->L[edgeNum], (countBoth ? incident[edge.i].nbEdges : 0) + incident[edge.j].nbEdges - skipSelf);
    int const vertices[] = { countBoth ? edge.i : -1, edge.j };
    for (int vNum = 0; vNum < ARRAY_SIZE(vertices); ++vNum) {
      int v = vertices[vNum];
      if (v >= 0) {
        for (int incid = 0; incid < incident[v].nbEdges; ++incid) {
          int edgeNum2 = incident[v].edges[incid];
          if (edgeNum2 == edgeNum && skipSelf > 0) {
            --skipSelf; // les boucles obtiennent des boucles : dans le cas non orienté, elles sont sautées une fois, pas plus
          } else {
            AddArc(lineG, edgeNum, edgeNum2);
          }
        }
      }
    }
  }

  free(edges);
  for (int i = 0; i < rootG->n; ++i) {
    free(incident[i].edges);
  }
  free(incident);

  return lineG;
}


typedef struct {
  graph const * restrict lineG;
  bool checkIsLineGraph; // vérifier si le graphe est bien un graphe ligne
  int * restrict nbRootNodes; // nombre de sommets dans le graphe racine (ce n'est pas un tableau, juste une référence)
  int8_t * restrict nbDecEnds; // nombre d'extrémités identifiées (décidées) dans le graphe racine
  couple * restrict linesEnds; // identifiants des extrémités
} root_graph_data;

static int LineComponentSpecCase(graph const * restrict lineG, int lineNode1, int lineNode2,
    int nbNeighOfBoth, int neighOfBoth[restrict], bits_t isNeighOfOne[BITNSLOTS(lineG->n)], bits_t isEnqueued[BITNSLOTS(lineG->n)])
/*
  Gère les cas particuliers de l'algorithme ILIGRA.
  En cours d'implémentation...!!
  nbNeighOfBoth vaut soit 1 soit 2.
*/
{
  Warning(GGWARN_NONHANDLED_CASE, "-op line-graph-root"); // malheureusement, il y a un fâcheux TODO plus bas

  // calcule l'ordre (nombre de nœuds) de la composante connexe, en s’arrêtant à 7
  int queueBegin = 0, queueEnd = 1;
  int queueOfNeighbs[7] = { lineNode1 };
  int const orderLimit = ARRAY_SIZE(queueOfNeighbs);
  BITSET(isEnqueued, lineNode1);
  while (queueBegin < queueEnd && queueEnd < orderLimit) {
    int lineNode = queueOfNeighbs[queueBegin];
    ++queueBegin;
    for (int neigh = 0; neigh < lineG->d[lineNode] && queueEnd < orderLimit; ++neigh) {
      int neighNode = lineG->L[lineNode][neigh];
      if (!isEnqueued[neighNode]) {
         queueOfNeighbs[queueEnd] = lineG->L[lineNode][neigh];
         ++queueEnd;
         BITSET(isEnqueued, neighNode);
      }
    }
  }
  int const compOrder = queueEnd;

  int const lineNode3 = neighOfBoth[0]; // choix de n_u
  int nbLn3Neighbs = 0, ln3Neighbs[3]; // voisins de n_u excluant lineNode1 et lineNode2
  for (int neigh = 0; neigh < lineG->d[lineNode3] && nbLn3Neighbs < 3; ++neigh) {
    int lineNode = lineG->L[lineNode3][neigh];
    if (lineNode != lineNode1 && lineNode != lineNode2) {
      ln3Neighbs[nbLn3Neighbs] = lineNode;
      ++nbLn3Neighbs;
    }
  }

  // ici commencent les tests : on renvoie le voisin de n_u
  bool const fifthLnNotInOne = false; // TODO : n_x n'appartient pas à C
  if (nbLn3Neighbs == 0) {
    if (nbNeighOfBoth == 1) {
      if (compOrder == 3) {
        return -2; // cas du triangle : pas de graphe racine unique
      } else if (compOrder >= 4) {
        return lineNode1;
      }
    } else if (!GraphHasArc(lineG, lineNode3, neighOfBoth[1])) {
      if (compOrder == 4 || (compOrder >= 5 && fifthLnNotInOne)) {
        return lineNode2;
      }
    }
  } else if (nbLn3Neighbs == 1) {
    if (nbNeighOfBoth == 1) {
      if (compOrder == 4 || (compOrder >= 5 && fifthLnNotInOne)) {
        return lineNode2;
      }
    } else if (!GraphHasArc(lineG, lineNode3, neighOfBoth[1])) {
      if (GraphHasArc(lineG, neighOfBoth[1], ln3Neighbs[0])) {
        if (compOrder == 5 || (compOrder >= 6 && fifthLnNotInOne)) {
          return lineNode2;
        }
      } else if (BITTEST(isNeighOfOne, ln3Neighbs[0])) {
        return lineNode2;
      }
    }
  } else if (nbLn3Neighbs == 2) {
    if (!GraphHasArc(lineG, ln3Neighbs[0], ln3Neighbs[1])) {
      if (nbNeighOfBoth == 1 || !GraphHasArc(lineG, neighOfBoth[0], neighOfBoth[1])) {
        return lineNode2;
      }
    } else if (GraphHasArc(lineG, ln3Neighbs[0], ln3Neighbs[1]) &&
        ((GraphHasArc(lineG, lineNode1, ln3Neighbs[0]) && GraphHasArc(lineG, lineNode1, ln3Neighbs[1])) ||
          (GraphHasArc(lineG, lineNode2, ln3Neighbs[0]) && GraphHasArc(lineG, lineNode2, ln3Neighbs[1])))) {
      return lineNode2;
    } else {
      if (nbNeighOfBoth == 1) {
        if (compOrder == 5 || (compOrder >= 6 && fifthLnNotInOne)) {
          return lineNode2;
        }
      } else if (!GraphHasArc(lineG, neighOfBoth[0], neighOfBoth[1])) {
        if (compOrder == 6 || (compOrder >= 7 && fifthLnNotInOne)) {
          return lineNode2;
        }
      }
    }
  }
  return -1; // aucun cas correspondant : l'algorithme se débrouillera
}

static bool RootOfComposedLineComponent(root_graph_data data, int const lineNode1,
    int nodesBufs[][data.lineG->n], bits_t bitsBufs[][BITNSLOTS(data.lineG->n)])
/*
  Appelée par RootOfLineGraph() pour une composante connexe.
  Renvoie faux si le graphe ne peut pas être un graphe ligne.
  N'alloue rien sur le tas. bitsBufs est initialement rempli de zéros, et l'est également à la fin.
  La grosse partie consiste à traiter complètement le nœud-ligne donné en paramètre (lineNode1).
  Traiter un nœud-ligne consiste à déterminer quelle est son extrémité commune avec chacun de ses voisins.
  Ensuite, une boucle traite le reste de la composante connexe,
  car il est alors facile de traiter un nœud-ligne dont une extrémité est déjà décidée.
*/
{
  graph const * lineG = data.lineG;
  int nodesBufNum = 0;
  int nbHalfExamined = 0, * restrict halfExamined = nodesBufs[nodesBufNum]; // liste des nœuds-lignes ayant nbDecEnds à 1
  ++nodesBufNum;
  #define firstEndFound(lineNodeExpr, end) \
    do { \
      int lineNode = lineNodeExpr; \
      halfExamined[nbHalfExamined] = lineNode, ++nbHalfExamined; \
      data.linesEnds[lineNode].i = end, data.nbDecEnds[lineNode] = 1; \
    } while (false)
  #define secondEndFound(lineNodeExpr, end) \
    do { \
      int lineNode = lineNodeExpr; \
      data.linesEnds[lineNode].j = end, data.nbDecEnds[lineNode] = 2; \
    } while (false)

  int const lineNode2 = lineG->L[lineNode1][0], // lineNode2 est un voisin de lineNode1
    rootNode1 = *data.nbRootNodes, rootNode2 = rootNode1 + 1;
  *data.nbRootNodes += 2;
  data.linesEnds[lineNode1] = (couple){ rootNode1, rootNode2 }; // lineNode1 est placé entre deux nouveaux nœuds
  data.nbDecEnds[lineNode1] = 2;
  firstEndFound(lineNode2, rootNode1);

  bits_t * restrict isNeighOfOne = bitsBufs[0], // union des voisins de lineNode1 et de lineNode2
    * restrict isNeighOfBoth = bitsBufs[1]; // intersection
  int nbNeighOfBoth = 0, * restrict neighOfBoth = nodesBufs[nodesBufNum];
  ++nodesBufNum;
  for (int neigh = 0; neigh < lineG->d[lineNode2]; ++neigh) {
    BITSET(isNeighOfOne, lineG->L[lineNode2][neigh]);
  }
  for (int neigh = 0; neigh < lineG->d[lineNode1]; ++neigh) {
    int const lineNode3 = lineG->L[lineNode1][neigh];
    if (BITTEST(isNeighOfOne, lineNode3)) {
      BITSET(isNeighOfBoth, lineNode3);
      neighOfBoth[nbNeighOfBoth] = lineNode3;
      ++nbNeighOfBoth;
    } else { // nœud voisin de lineNode1 mais pas de lineNode2
      BITSET(isNeighOfOne, lineNode3);
      if (lineNode3 != lineNode2) {
        firstEndFound(lineNode3, rootNode2);
      }
    }
  }

  if (nbNeighOfBoth >= 1) {
    // indice dans neighOfBoth d'un nœud-ligne n_u qui serait incident à rootNode2 (plutôt qu'à rootNode1)
    int neigh = nbNeighOfBoth;
    if (nbNeighOfBoth <= 2) {
      // s'il n'y a que deux voisins communs, n_u aurait au moins 5 voisins
      // et ils sont tous également voisins de lineNode1 ou lineNode2
      for (neigh = 0; neigh < nbNeighOfBoth; ++neigh) {
        int lineNode3 = neighOfBoth[neigh], nbNeigh = lineG->d[lineNode3];
        if (nbNeigh < 5) goto not_between_both1;
        for (int neigh2 = 0; neigh2 < lineG->d[lineNode3]; ++neigh2) {
          int lineNode4 = lineG->L[lineNode3][neigh2];
          if (!BITTEST(isNeighOfOne, lineNode4)) {
            goto not_between_both1;
          }
        }
        break; // n_u trouvé
      not_between_both1: ;
      }
      if (neigh >= nbNeighOfBoth) { // n_u non trouvé : cas particulier
        int firstRootNode =
            LineComponentSpecCase(lineG, lineNode1, lineNode2, nbNeighOfBoth, neighOfBoth, isNeighOfOne, bitsBufs[2]);
        if (firstRootNode == -2) {
          return false; // cas invalide
        } else if (firstRootNode >= 0) {
          firstEndFound(neighOfBoth[0], firstRootNode);
        }
      }
    } else {
      // s'il y a au moins trois voisins communs, n_u ne serait connecté à aucun des autres voisins
      // communs à lineNode1 et lineNode2, qui forment une clique
      bits_t * isInClique = bitsBufs[2];
      int lineNode3 = neighOfBoth[0]; // on étudie le premier voisin commun
      bool firstIsInClique = false;
      for (int neigh2 = 0; neigh2 < lineG->d[lineNode3]; ++neigh2) {
        int lineNode4 = lineG->L[lineNode3][neigh2];
        if (BITTEST(isNeighOfBoth, lineNode4)) {
          firstIsInClique = true; // il est connecté à un autre voisin : il est dans la clique
          BITSET(isInClique, lineNode4); // on marque tous les nœuds de la clique
        }
      }
      if (!firstIsInClique) {
        neigh = 0; // n_u trouvé
      } else {
        for (neigh = 1; neigh < nbNeighOfBoth; ++neigh) {
          if (!BITTEST(isInClique, neighOfBoth[neigh])) {
            break; // n_u trouvé
          }
        }
        for (int neigh2 = 0; neigh2 < lineG->d[lineNode3]; ++neigh2) {
          BITCLEAR(isInClique, lineG->L[lineNode3][neigh2]);
        }
      }
    }
    if (neigh < nbNeighOfBoth) { // n_u trouvé
      int lineNode3 = neighOfBoth[neigh];
      firstEndFound(lineNode3, rootNode2);
      BITCLEAR(isNeighOfBoth, lineNode3); // on le retire de l'ensemble pour ne garder que la clique
      --nbNeighOfBoth;
      SWAP(neighOfBoth[neigh], neighOfBoth[nbNeighOfBoth]);
    }
  }
  for (int lnList[] = { lineNode1, lineNode2 }, lnNum = 0; lnNum < ARRAY_SIZE(lnList); ++lnNum) {
    int ln = lnList[lnNum];
    for (int neigh = 0; neigh < lineG->d[ln]; ++neigh) {
      BITCLEAR(isNeighOfOne, lineG->L[ln][neigh]);
    }
  }

  bits_t * restrict cliqueMarkers = bitsBufs[3];
  if (data.checkIsLineGraph) {
    if (!IsClique(lineG, nbNeighOfBoth, neighOfBoth, cliqueMarkers)) {
      return false;
    }
    // voisins de lineNode1 sans neighOfBoth et sans lineNode2
    int nbSpecificNeigh = 0, * restrict specificNeigh = nodesBufs[nodesBufNum];
    BITSET(isNeighOfBoth, lineNode2);
    for (int neigh = 0; neigh < lineG->d[lineNode1]; ++neigh) {
      int lineNode3 = lineG->L[lineNode1][neigh];
      if (!BITTEST(isNeighOfBoth, lineNode3)) {
        specificNeigh[nbSpecificNeigh] = lineNode3;
        ++nbSpecificNeigh;
      }
    }
    BITCLEAR(isNeighOfBoth, lineNode2);
    if (!IsClique(lineG, nbSpecificNeigh, specificNeigh, cliqueMarkers)) {
      return false;
    }
  }
  for (int neigh = 0; neigh < nbNeighOfBoth; ++neigh) {
    firstEndFound(neighOfBoth[neigh], rootNode1); // les voisins communs restants sont incidents à rootNode1
    BITCLEAR(isNeighOfBoth, neighOfBoth[neigh]);
  }

  while (nbHalfExamined > 0) { // traite le reste de la composante connexe
    --nbHalfExamined;
    int const lineNode3 = halfExamined[nbHalfExamined], newRootNode = *data.nbRootNodes;
    ++*data.nbRootNodes; // pour un nœud-ligne avec déjà une extrémité, on crée l'autre extrémité
    secondEndFound(lineNode3, newRootNode);
    int nbTouchedNeigh = 0, * restrict touchedNeigh = nodesBufs[nodesBufNum];
    for (int neigh = 0; neigh < lineG->d[lineNode3]; ++neigh) {
      int lineNode4 = lineG->L[lineNode3][neigh]; // chaque nœud-ligne voisin a une nouvelle extrémité connue
      if (data.nbDecEnds[lineNode4] == 0) {
        firstEndFound(lineNode4, newRootNode);
      } else if (data.nbDecEnds[lineNode4] == 1 && data.linesEnds[lineNode3].i != data.linesEnds[lineNode4].i) {
        secondEndFound(lineNode4, newRootNode);
      } else {
        continue;
      }
      if (data.checkIsLineGraph) {
        touchedNeigh[nbTouchedNeigh] = lineNode4;
        ++nbTouchedNeigh;
      }
    }
    if (data.checkIsLineGraph && !IsClique(lineG, nbTouchedNeigh, touchedNeigh, cliqueMarkers)) {
      return false;
    }
    while (nbHalfExamined > 0 && data.nbDecEnds[halfExamined[nbHalfExamined - 1]] != 1) {
      --nbHalfExamined; // les voisins traités ne sont éliminés du tableau qu'ici
    }
  }
  return true;

  #undef firstEndFound
  #undef secondEndFound
}

graph * RootOfLineGraph(graph const * lineG, bool checkIsLineGraph)
/*
  Renvoie le graphe racine d'un graphe ligne s'il en existe un et un seul.
  Le graphe ligne doit être simple et non orienté, sinon le résultat est imprévu (plantage possible).
  Définition du graphe racine :
  - Chaque nœud (dit nœud-ligne) de lineG devient une arête dans le graphe rootG renvoyé et réciproquement.
  - Chaque nœud voisin dans lineG devient une arête ayant une extrémité en commun dans rootG et réciproquement.
  - Il n'y a pas de nœud isolé.
  L'algorithme utilisé est ILIGRA (Inverse LIne GRaph Algorithm).
  Complexité temporelle : O(n) s'il n'est pas nécessaire de vérifier que le graphe est un graphe ligne, sinon O(n+m).
*/
{
  assert(lineG != NULL && lineG->sym);
  graph * rootG = NULL;
  root_graph_data data = { lineG, checkIsLineGraph, (int[1]){} };
  ALLOC0(data.nbDecEnds, lineG->n); // nombre d'extrémités identifiées (décidées) dans le graphe racine
  ALLOC(data.linesEnds, lineG->n); // identifiants des extrémités
  typedef int ints_for_nodes[lineG->n];
  typedef bits_t bits_for_nodes[BITNSLOTS(lineG->n)];
  NALLOC(ints_for_nodes, nodesBufs, checkIsLineGraph ? 3 : 2); // pour plus de simplicité, on alloue tous les tableaux d'un coup
  NALLOC0(bits_for_nodes, bitsBufs, checkIsLineGraph ? 4 : 3);
  for (int lineNode = 0; lineNode < lineG->n; ++lineNode) {
    if (data.nbDecEnds[lineNode] >= 2) { // nœud-ligne déjà traité
    } else if (lineG->d[lineNode] <= 0) { // nœud-ligne isolé
      data.nbDecEnds[lineNode] = 2;
      data.linesEnds[lineNode] = (couple){ *data.nbRootNodes, *data.nbRootNodes + 1 };
      *data.nbRootNodes += 2;
    } else {
      bool isLineGraph = RootOfComposedLineComponent(data, lineNode, nodesBufs, bitsBufs);
      if (!isLineGraph) {
        goto let_it_free;
      }
    }
  }
  rootG = Edges2Graph(*data.nbRootNodes, lineG->n, data.linesEnds);
let_it_free:
  free(nodesBufs);
  free(bitsBufs);
  free(data.nbDecEnds);
  free(data.linesEnds);
  return rootG;
}
