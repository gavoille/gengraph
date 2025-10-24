#include "algos.h"
#include "../conv.h"


typedef struct {
  graph const * restrict lineG;
  bool checkIsLineGraph; // vérifier si le graphe est bien un graphe ligne
  int * restrict nbRootNodes; // nombre de sommets dans le graphe racine (ce n'est pas un tableau, juste une référence)
  int8_t * restrict nbDecEnds; // nombre d'extrémités identifiées (décidées) dans le graphe racine
  couple * restrict linesEnds; // identifiants des extrémités
} root_graph_data;

static bool AllHaveBitOn(int n, int const T[n], bits_t bits[])
/* Renvoie vrai si et seulement si, pour chaque i dans T, bits[i] vaut vrai. */
{
  for (int i = 0; i < n; ++i) {
    if (!bit(bits, T[i])) {
      return false;
    }
  }
  return true;
}

static bool RootOfComposedLineComponent(root_graph_data data, int const lineNode1,
    int nodesBufs[][data.lineG->n], bits_t bitsBufs[][bitnslots(data.lineG->n)])
/*
  Appelée par RootOfLineGraph() pour une composante connexe.
  Renvoie faux si le graphe ne peut pas être un graphe ligne.
  N'alloue rien sur le tas. bitsBufs est initialement rempli de zéros,
  et l'est également à la fin.

  La grosse partie consiste à traiter complètement le nœud-ligne donné
  en paramètre (lineNode1). Traiter un nœud-ligne consiste à déterminer
  quelle est son extrémité commune avec chacun de ses voisins.
  Ensuite, une boucle traite le reste de la composante connexe,
  car il est alors facile de traiter un nœud-ligne dont une extrémité
  est déjà décidée.
*/
{
  graph const * lineG = data.lineG;
  int nodesBufNum = 0;
  int endHalfExamined = 0, * restrict halfExamined = nodesBufs[nodesBufNum]; // liste des nœuds-lignes ayant nbDecEnds à 1
  ++nodesBufNum;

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
      if (lineNode3 != lineNode2) {
        firstEndFound(lineNode3, rootNode2);
      }
    }
  }

  int lineNode3 = -1; // n_u de l'article, qui formerait un triangle avec lineNode1 et lineNode2
  if (nbNeighOfBoth >= 1) {
    int neigh = nbNeighOfBoth; // indice de lineNode3 dans neighOfBoth
    if (nbNeighOfBoth == 1) { // s'il y a un voisin commun
      int lineNode3 = neighOfBoth[0];
      if (data.checkIsLineGraph && lineG->d[lineNode1] == 2 &&
          lineG->d[lineNode2] == 2 && lineG->d[lineNode3] == 2) {
        return false; // lineG est un triangle
      }
      if (!AllHaveBitOn(lineG->d[lineNode3], lineG->L[lineNode3], isNeighOfOne)) {
        // il y a un voisin connecté à ni lineNode1 ni lineNode2 : triangle impossible
      } else if (lineG->d[lineNode3] >= 5) {
        // il y a au moins trois voisins : triangle
        neigh = 0;
      } else {
        int nbOtherNeigh = 0, otherNeigh[2]; // voisins de lineNode3 et de soit lineNode1 soit lineNode2
        for (int neigh2 = 0; neigh2 < lineG->d[lineNode3]; ++neigh2) {
          int lineNode4 = lineG->L[lineNode3][neigh2];
          if (lineNode4 != lineNode1 && lineNode4 != lineNode2) {
            otherNeigh[nbOtherNeigh] = lineNode4;
            ++nbOtherNeigh;
          }
        }
        if (nbOtherNeigh == 2) {
          int lineNode4 = otherNeigh[0], lineNode5 = otherNeigh[1];
          bits_t * neighOfLn4 = bitsBufs[2]; // voisins de lineNode4
          for (int neigh2 = 0; neigh2 < lineG->d[lineNode4]; ++neigh2) {
            bit_on(neighOfLn4, lineG->L[lineNode4][neigh2]);
          }
          if (!bit(neighOfLn4, lineNode5)) {
            neigh = 0; // les deux voisins ne sont pas liés : triangle
          }
          for (int neigh2 = 0; neigh2 < lineG->d[lineNode5]; ++neigh2) {
            int lineNode6 = lineG->L[lineNode5][neigh2];
            if (lineNode6 != lineNode3 && bit(neighOfLn4, lineNode6)) {
              neigh = 0; // un voisin commun : triangle
            }
          }
          for (int neigh2 = 0; neigh2 < lineG->d[lineNode4]; ++neigh2) {
            bit_off(neighOfLn4, lineG->L[lineNode4][neigh2]); // remet à zéro
          }
        } else if (nbOtherNeigh == 1) {
          int lineNode4 = otherNeigh[0], neigh2, lineNode5;
          for (neigh2 = 0; neigh2 < lineG->d[lineNode4]; ++neigh2) {
            lineNode5 = lineG->L[lineNode4][neigh2];
            if (lineNode5 != lineNode1 && lineNode5 != lineNode2 && lineNode5 != lineNode3) {
              break;
            }
          }
          if (neigh2 < lineG->d[lineNode4] && !bit(isNeighOfOne, lineNode5)) {
            neigh = 0; // un voisin adjacent à ni lineNode1 ni lineNode2
          }
        }
      }
    } else if (nbNeighOfBoth == 2) { // s'il y a deux voisins communs
      if (!GraphHasArc(lineG, neighOfBoth[0], neighOfBoth[1])) {
        // si on n'a pas une clique de 4, l'un des deux forme forcément un triangle
        for (neigh = 0; neigh < nbNeighOfBoth; ++neigh) {
          int lineNode3 = neighOfBoth[neigh];
          if (lineG->d[lineNode3] >= 5 &&
              AllHaveBitOn(lineG->d[lineNode3], lineG->L[lineNode3], isNeighOfOne)) {
            // il y a au moins trois voisins, tous connectés à soit lineNode1 soit lineNode2 : triangle
            break;
          }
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
        if (bit(isNeighOfBoth, lineNode4)) {
          firstIsInClique = true; // il est connecté à un autre voisin : il est dans la clique
          bit_on(isInClique, lineNode4); // on marque tous les nœuds de la clique
        }
      }
      if (!firstIsInClique) {
        neigh = 0; // n_u trouvé
      } else {
        for (neigh = 1; neigh < nbNeighOfBoth; ++neigh) {
          if (!bit(isInClique, neighOfBoth[neigh])) {
            break; // n_u trouvé
          }
        }
        for (int neigh2 = 0; neigh2 < lineG->d[lineNode3]; ++neigh2) {
          bit_off(isInClique, lineG->L[lineNode3][neigh2]);
        }
      }
    }
    if (neigh < nbNeighOfBoth) { // n_u trouvé
      lineNode3 = neighOfBoth[neigh];
      firstEndFound(lineNode3, rootNode2);
      bit_off(isNeighOfBoth, lineNode3); // on le retire de l'ensemble pour ne garder que la clique
      --nbNeighOfBoth;
      SWAP(neighOfBoth[neigh], neighOfBoth[nbNeighOfBoth]);
    }
  }

  // on réinitialise le tableau isNeighOfOne
  int lnList[] = { lineNode1, lineNode2 };
  for (int lnNum = 0; lnNum < array_len(lnList); ++lnNum) {
    int ln = lnList[lnNum];
    for (int neigh = 0; neigh < lineG->d[ln]; ++neigh) {
      bit_off(isNeighOfOne, lineG->L[ln][neigh]);
    }
  }

  bits_t * restrict cliqueMarkers = bitsBufs[3];
  if (data.checkIsLineGraph) {
    if (!IsClique(lineG, nbNeighOfBoth, neighOfBoth, cliqueMarkers)) {
      return false;
    }
    // voisins de lineNode1 sans neighOfBoth et sans lineNode2
    int nbSpecificNeigh = 0, * restrict specificNeigh = nodesBufs[nodesBufNum];
    bit_on(isNeighOfBoth, lineNode2); // pour exclure lineNode2
    for (int neigh = 0; neigh < lineG->d[lineNode1]; ++neigh) {
      int lineNode4 = lineG->L[lineNode1][neigh];
      if (!bit(isNeighOfBoth, lineNode4)) {
        specificNeigh[nbSpecificNeigh] = lineNode4;
        ++nbSpecificNeigh;
      }
    }
    bit_off(isNeighOfBoth, lineNode2);
    if (!IsClique(lineG, nbSpecificNeigh, specificNeigh, cliqueMarkers)) {
      return false;
    }
  }
  for (int neigh = 0; neigh < nbNeighOfBoth; ++neigh) {
    firstEndFound(neighOfBoth[neigh], rootNode1); // les voisins communs restants sont incidents à rootNode1
    bit_off(isNeighOfBoth, neighOfBoth[neigh]);
  }

  // traite le reste de la composante connexe
  for (int beginHalfExamined = 0; beginHalfExamined < endHalfExamined; ++beginHalfExamined) {
    int const lineNode4 = halfExamined[beginHalfExamined];
    if (data.nbDecEnds[lineNode4] == 1) {
      int const newRootNode = *data.nbRootNodes;
      ++*data.nbRootNodes; // pour un nœud-ligne avec déjà une extrémité, on crée l'autre extrémité
      secondEndFound(lineNode4, newRootNode);
      int nbTouchedNeigh = 0, * restrict touchedNeigh = nodesBufs[nodesBufNum];
      for (int neigh = 0; neigh < lineG->d[lineNode4]; ++neigh) {
        int lineNode5 = lineG->L[lineNode4][neigh]; // chaque nœud-ligne voisin a une nouvelle extrémité connue
        if (data.nbDecEnds[lineNode5] == 0) {
          firstEndFound(lineNode5, newRootNode);
        } else if (data.nbDecEnds[lineNode5] == 1 && data.linesEnds[lineNode4].i != data.linesEnds[lineNode5].i) {
          secondEndFound(lineNode5, newRootNode); // sauf s'il avait déjà une extrémité en commun
        } else {
          continue;
        }
        if (data.checkIsLineGraph) {
          touchedNeigh[nbTouchedNeigh] = lineNode5;
          ++nbTouchedNeigh;
        }
      }
      if (data.checkIsLineGraph && !IsClique(lineG, nbTouchedNeigh, touchedNeigh, cliqueMarkers)) {
        return false;
      }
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
  typedef bits_t bits_for_nodes[bitnslots(lineG->n)];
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
