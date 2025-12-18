#include "algos.h"
#include "../util/sort.h"
#include "../conv.h"


typedef struct {
  graph const * restrict lineG;
  bool checkIsLineGraph; // vérifier si le graphe est bien un graphe ligne
  int * restrict nbRootNodes; // nombre de sommets dans le graphe racine (ce n'est pas un tableau, juste une référence)
  int8_t * restrict nbDecEnds; // nombre d'extrémités identifiées (décidées) dans le graphe racine
  couple * restrict linesEnds; // pour chaque nœud-ligne, l'arête correspondante dans le graphe racine
  bits_t * restrict onlyOneClique; // pour chaque nœud-ligne, mis à vrai lorsqu'il est détecté comme étant dans une seule clique
} root_graph_data;

static bool OtherNeighOfOne(int queueLen, int const queue[queueLen],
  int holeLen, int const hole[holeLen], bits_t isNeighOfOne[])
/*
  Indique si queue contient un élément qui n'est pas dans hole mais a
  son bit à vrai dans isNeighOfOne. Si queueLen <= holeLen, on renvoie
  faux parce qu'on suppose que tous les éléments de hole se trouvent
  dans queue.
*/
{
  if (queueLen <= holeLen) {
    return false;
  }
  int const * lineNode = queue;
  while (GetIndexLinear(*lineNode, hole, holeLen) >= 0) {
    ++lineNode;
  }
  return bit(isNeighOfOne, *lineNode);
}

static int GetLineNodeDoingTriangle(graph const * restrict lineG, int lineNode1, int lineNode2,
    int nbNeighOfBoth, int neighOfBoth[nbNeighOfBoth], bits_t isNeighOfBoth[], bits_t isNeighOfOne[],
    bits_t otherBitBuf[])
/*
  L'une des parties les plus compliquées de l'algorithme consiste à
  déterminer si, au sein de neighOfBoth (les voisins communs à lineNode1
  et lineNode2), il y a un nœud-ligne qui doit former un triangle avec
  lineNode1 et lineNode2 dans le graphe racine, et donc n'est pas
  incident à firstRootNode contrairement à tous les autres. Ce
  nœud-ligne particulier est nommé n_u dans l'article sur ILIGRA.

  Cette fonction renvoie :
  - -1 si le graphe est invalide (triangle ou pas un graphe ligne) ;
  - nbNeighOfBoth s'il n'y a aucun n_u ;
  - l'indice de n_u dans neighOfBoth sinon.
*/
{
  if (nbNeighOfBoth >= 3) {
    // s'il y a au moins trois voisins communs, n_u ne serait connecté à aucun des autres voisins
    // communs à lineNode1 et lineNode2, qui forment une clique
    bits_t * isInClique = otherBitBuf;
    int lineNode3 = neighOfBoth[0]; // on étudie les adjacences du premier voisin commun
    bool firstIsInClique = false;
    for (int neigh = 0; neigh < lineG->d[lineNode3]; ++neigh) {
      int lineNode4 = lineG->L[lineNode3][neigh];
      if (bit(isNeighOfBoth, lineNode4)) {
        firstIsInClique = true; // il est connecté à un autre voisin : il est dans la clique
        bit_on(isInClique, lineNode4); // on marque tous les nœuds de la clique
      }
    }
    if (!firstIsInClique) {
      return 0;
    } else {
      int result;
      for (result = 1; result < nbNeighOfBoth; ++result) {
        if (!bit(isInClique, neighOfBoth[result])) {
          break;
        }
      }
      for (int neigh = 0; neigh < lineG->d[lineNode3]; ++neigh) {
        bit_off(isInClique, lineG->L[lineNode3][neigh]); // remet à zéro
      }
      return result;
    }
    return nbNeighOfBoth;

  } else if (nbNeighOfBoth == 2 && GraphHasArc(lineG, neighOfBoth[0], neighOfBoth[1])) {
    // deux voisins communs mais adjacents : triangle impossible
    return nbNeighOfBoth;

  } else if (nbNeighOfBoth == 1 && lineG->d[lineNode1] == 2 &&
      lineG->d[lineNode2] == 2 && lineG->d[neighOfBoth[0]] == 2) {
    return -1; // le graphe est un triangle
  }

  // s'il y a deux voisins communs non adjacents, l'un des deux forme forcément un triangle ;
  // s'il y a un seul voisin commun, il est possible qu'il forme un triangle
  for (int candidate = 0; candidate < nbNeighOfBoth; ++candidate) {
    int lineNode3 = neighOfBoth[candidate];
    for (int neigh = 0; neigh < lineG->d[lineNode3] && neigh < 5; ++neigh) {
      if (!bit(isNeighOfOne, lineG->L[lineNode3][neigh])) {
        // il y a un voisin connecté à ni lineNode1 ni lineNode2 : triangle impossible
        return nbNeighOfBoth == 2 ? 1 - candidate : nbNeighOfBoth;
        // s'il y a un autre candidat, il faut donc le choisir
      }
    }
    if (lineG->d[lineNode3] >= 5) {
      // il y a au moins trois autres voisins : triangle
      return candidate;
    }
  }
  // ici, chaque voisin commun a au maximum deux autres voisins

  // parcours en largeur pour capturer jusqu'à 7 sommets de la composante connexe
  int queueBegin = 0, queueEnd = 1;
  int queue[7] = { lineNode1 };
  bits_t * isEnqueued = otherBitBuf;
  int const queueSize = array_len(queue);
  bit_on(isEnqueued, lineNode1);
  while (queueBegin < queueEnd && queueEnd < queueSize) {
    int lineNode = queue[queueBegin];
    ++queueBegin;
    for (int neigh = 0; neigh < lineG->d[lineNode] && queueEnd < queueSize; ++neigh) {
      int neighNode = lineG->L[lineNode][neigh];
      if (!bit(isEnqueued, neighNode)) {
         queue[queueEnd] = lineG->L[lineNode][neigh];
         ++queueEnd;
         bit_on(isEnqueued, neighNode);
      }
    }
  }
  for (int queueIndex = 0; queueIndex < queueEnd; ++queueIndex) {
    bit_off(isEnqueued, queue[queueIndex]); // remet à zéro
  }

  for (int candidate = 0; candidate < nbNeighOfBoth; ++candidate) {
    int lineNode3 = neighOfBoth[candidate],
      nbNeighLn3 = 0, neighLn3[2]; // voisins de lineNode3 sauf lineNode1 et lineNode2
    for (int neigh = 0; neigh < lineG->d[lineNode3]; ++neigh) {
      int lineNode4 = lineG->L[lineNode3][neigh];
      if (lineNode4 != lineNode1 && lineNode4 != lineNode2) {
        neighLn3[nbNeighLn3] = lineNode4;
        ++nbNeighLn3;
      }
    }
    if (nbNeighOfBoth == 2 && nbNeighLn3 >= 1 &&
        !GraphHasArc(lineG, neighOfBoth[1 - candidate], neighLn3[0])) {
      // l'autre candidat n'est pas voisin : triangle
      return candidate;
    }
    if (nbNeighLn3 == 2) { // deux autres voisins
      int lineNode4 = neighLn3[0], lineNode5 = neighLn3[1];
      if (lineG->d[lineNode4] > lineG->d[lineNode5]) {
        swap(&lineNode4, &lineNode5);
      }
      if (!GraphHasArc(lineG, lineNode4, lineNode5) ||
          GraphHasArc(lineG, lineNode1, lineNode4) == GraphHasArc(lineG, lineNode1, lineNode5)) {
        // les deux nœuds ne sont pas liés, ou forment un triangle avec un des deux premiers : triangle
        return candidate;
      }
    }
    if (nbNeighLn3 >= 1) {
      int hole[6] = { lineNode1, lineNode2 }, holeLen = 2;
      hm_memcpy(hole + holeLen, neighOfBoth, nbNeighOfBoth);
      holeLen += nbNeighOfBoth;
      hm_memcpy(hole + holeLen, neighLn3, nbNeighLn3);
      holeLen += nbNeighLn3;
      if (!OtherNeighOfOne(queueEnd, queue, holeLen, hole, isNeighOfOne)) {
        return candidate;
      }
    }
  }
  return nbNeighOfBoth;
}

static bool RootOfLineConnectedComponent(root_graph_data data, int const lineNode1,
    int nodesBufs[][data.lineG->n], bits_t bitsBufs[][bitnslots(data.lineG->n)])
/*
  Appelée par RootOfLineGraph() pour une composante connexe. Renvoie
  faux si le graphe ne peut pas être un graphe ligne. N'alloue rien sur
  le tas. bitsBufs est initialement rempli de zéros, et l'est également
  à la fin.

  La grosse partie consiste à trouver quels nœuds-lignes sont incidents
  à la première extrémité du nœud-ligne donné en paramètre (lineNode1).
  Ensuite, une boucle traite le reste de la composante connexe, en
  créant la seconde extrémité d'un nœud et déterminant les nœuds-lignes
  incidents, jusqu'à ce que tous les nœuds-lignes aient deux extrémités.
*/
{
  graph const * lineG = data.lineG;
  int endHalfExamined = 0, * restrict halfExamined = nodesBufs[0]; // liste des nœuds-lignes ayant nbDecEnds à 1

  #define firstEndFound(lineNodeExpr, end) \
    do { \
      int lineNode = lineNodeExpr; \
      halfExamined[endHalfExamined] = lineNode, ++endHalfExamined; \
      data.linesEnds[lineNode].i = end, data.nbDecEnds[lineNode] = 1; \
    } while (false)
  #define secondEndFound(lineNodeExpr, end) \
    do { \
      int lineNode = lineNodeExpr; \
      data.linesEnds[lineNode].j = end, data.nbDecEnds[lineNode] = 2; \
    } while (false)

  int const lineNode2 = lineG->L[lineNode1][0], // lineNode2 est un voisin de lineNode1
    firstRootNode = *data.nbRootNodes;
  ++*data.nbRootNodes;
  if (data.nbDecEnds[lineNode2] != 0) {
    return false; // la composante connexe a connu un traitement partiel
  }
  firstEndFound(lineNode1, firstRootNode); // lineNode1 et lineNode2 sont tous les deux connectés à un nouveau nœud
  firstEndFound(lineNode2, firstRootNode);

  bits_t * restrict isNeighOfOne = bitsBufs[0], // union des voisins de lineNode1 et de lineNode2
    * restrict isNeighOfBoth = bitsBufs[1]; // intersection
  int nbNeighOfBoth = 0, * restrict neighOfBoth = nodesBufs[1];
  for (int neigh = 0; neigh < lineG->d[lineNode2]; ++neigh) {
    bit_on(isNeighOfOne, lineG->L[lineNode2][neigh]);
  }
  for (int neigh = 0; neigh < lineG->d[lineNode1]; ++neigh) {
    int const lineNode3 = lineG->L[lineNode1][neigh];
    if (bit(isNeighOfOne, lineNode3)) {
      bit_on(isNeighOfBoth, lineNode3);
      neighOfBoth[nbNeighOfBoth] = lineNode3;
      ++nbNeighOfBoth;
    } else { // nœud voisin de lineNode1 mais pas de lineNode2
      bit_on(isNeighOfOne, lineNode3);
    }
  }

  int indexOfSpecial = GetLineNodeDoingTriangle(lineG, lineNode1, lineNode2,
      nbNeighOfBoth, neighOfBoth, isNeighOfBoth, isNeighOfOne, bitsBufs[2]);
  if (indexOfSpecial < 0) {
    return false;
  } else if (indexOfSpecial < nbNeighOfBoth) {
    // n_u de l'article, qui forme un triangle avec lineNode1 et lineNode2
    int lineNode3 = neighOfBoth[indexOfSpecial];
    bit_off(isNeighOfBoth, lineNode3); // on le retire de l'ensemble pour ne garder que la clique
    --nbNeighOfBoth;
    swap(&neighOfBoth[indexOfSpecial], &neighOfBoth[nbNeighOfBoth]);
  }

  // on réinitialise le tableau isNeighOfOne
  for (int neigh = 0; neigh < lineG->d[lineNode1]; ++neigh) {
    bit_off(isNeighOfOne, lineG->L[lineNode1][neigh]);
  }
  for (int neigh = 0; neigh < lineG->d[lineNode2]; ++neigh) {
    bit_off(isNeighOfOne, lineG->L[lineNode2][neigh]);
  }

  if (data.checkIsLineGraph && !IsClique(lineG, nbNeighOfBoth, neighOfBoth)) {
    return false;
  }
  if (lineG->d[lineNode1] == nbNeighOfBoth + 1) {
    bit_on(data.onlyOneClique, lineNode1);
  }
  if (lineG->d[lineNode2] == nbNeighOfBoth + 1) {
    bit_on(data.onlyOneClique, lineNode2);
  }
  for (int neigh = 0; neigh < nbNeighOfBoth; ++neigh) {
    int lineNode3 = neighOfBoth[neigh];
    if (data.nbDecEnds[lineNode3] != 0) {
      return false; // la composante connexe a connu un traitement partiel
    }
    firstEndFound(lineNode3, firstRootNode); // les voisins communs restants sont incidents à rootNode1
    if (lineG->d[lineNode3] == nbNeighOfBoth + 1) {
      bit_on(data.onlyOneClique, lineNode3);
    }
    bit_off(isNeighOfBoth, lineNode3); // remet tout à zéro
  }

  // traite le reste de la composante connexe
  for (int beginHalfExamined = 0; beginHalfExamined < endHalfExamined; ++beginHalfExamined) {
    int const lineNode3 = halfExamined[beginHalfExamined];
    if (data.nbDecEnds[lineNode3] == 1) {
      int const newRootNode = *data.nbRootNodes;
      ++*data.nbRootNodes; // pour un nœud-ligne avec déjà une extrémité, on crée l'autre extrémité
      secondEndFound(lineNode3, newRootNode);
      if (!bit(data.onlyOneClique, lineNode3)) {
        int nbTouchedNeigh = 0, * restrict touchedNeigh = nodesBufs[1];
        for (int neigh = 0; neigh < lineG->d[lineNode3]; ++neigh) {
          int lineNode4 = lineG->L[lineNode3][neigh]; // chaque nœud-ligne voisin a une nouvelle extrémité connue
          if (data.nbDecEnds[lineNode4] == 0) {
            firstEndFound(lineNode4, newRootNode);
          } else if (data.nbDecEnds[lineNode4] == 1 && data.linesEnds[lineNode3].i != data.linesEnds[lineNode4].i) {
            secondEndFound(lineNode4, newRootNode); // sauf s'il avait déjà une extrémité en commun
          } else {
            if (data.linesEnds[lineNode3].i != data.linesEnds[lineNode4].i &&
                data.linesEnds[lineNode3].i != data.linesEnds[lineNode4].j) {
              return false; // le voisin a ses deux extrémités déterminées mais aucune en commun
            }
            continue;
          }
          touchedNeigh[nbTouchedNeigh] = lineNode4;
          ++nbTouchedNeigh;
        }
        if (data.checkIsLineGraph && !IsClique(lineG, nbTouchedNeigh, touchedNeigh)) {
          return false;
        }
        for (int neigh = 0; neigh < nbTouchedNeigh; ++neigh) {
          int lineNode4 = touchedNeigh[neigh];
          if (data.nbDecEnds[lineNode4] == 1 && lineG->d[lineNode4] == nbTouchedNeigh) {
            // le nœud-ligne a juste besoin d'une autre extrémité, et pas que ses voisins soient explorés
            // (on ne crée pas l'extrémité directement pour avoir un meilleur ordre des sommets)
            bit_on(data.onlyOneClique, lineNode4);
          }
        }
      }
    }
  }
  return true;

  #undef firstEndFound
  #undef secondEndFound
}

graph * RootOfLineGraph(graph const * lineG, bool checkIsLineGraph)
/*
  Renvoie le graphe racine d'un graphe ligne simple et non orienté, s'il
  en existe un et un seul.

  Définition du graphe racine :
  - Chaque nœud (dit nœud-ligne) de lineG devient une arête dans le
    graphe rootG renvoyé et réciproquement.
  - Chaque nœud voisin dans lineG devient une arête ayant une extrémité
    en commun dans rootG et réciproquement.
  - Il n'y a pas de nœud isolé.

  L'algorithme utilisé est ILIGRA (Inverse LIne GRaph Algorithm).
  Complexité temporelle : O(n) s'il n'est pas nécessaire de vérifier que
  le graphe est un graphe ligne, sinon O(n+m).
*/
{
  assert(lineG != NULL && lineG->sym);
  if (!lineG->sym || (checkIsLineGraph && !GraphIsSimple(lineG))) {
    FatalError(GGERR_NOT_SIMPLE_UNDIRECTED_GRAPH);
  }
  graph * rootG = NULL;
  root_graph_data data = { lineG, checkIsLineGraph, (int[1]){} };
  ALLOC0(data.nbDecEnds, lineG->n);
  ALLOC(data.linesEnds, lineG->n);
  ALLOC0(data.onlyOneClique, bitnslots(lineG->n));
  typedef int ints_for_nodes[lineG->n];
  typedef bits_t bits_for_nodes[bitnslots(lineG->n)];
  NALLOC(ints_for_nodes, nodesBufs, 2); // pour plus de simplicité, on alloue tous les tableaux d'un coup
  NALLOC0(bits_for_nodes, bitsBufs, 3);
  for (int lineNode = 0; lineNode < lineG->n; ++lineNode) {
    if (data.nbDecEnds[lineNode] >= 2) { // nœud-ligne déjà traité
    } else if (lineG->d[lineNode] <= 0) { // nœud-ligne isolé
      data.nbDecEnds[lineNode] = 2;
      data.linesEnds[lineNode] = (couple){ *data.nbRootNodes, *data.nbRootNodes + 1 };
      *data.nbRootNodes += 2;
    } else {
      bool isLineGraph = RootOfLineConnectedComponent(data, lineNode, nodesBufs, bitsBufs);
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
  free(data.onlyOneClique);
  return rootG;
}
