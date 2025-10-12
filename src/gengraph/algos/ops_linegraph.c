#include "algos.h"
#include "../conv.h"


typedef struct {
  graph const * restrict lineG;
  bool checkIsLineGraph; // vérifier si le graphe est bien un graphe ligne
  int * restrict nbRootNodes; // nombre de sommets dans le graphe racine (ce n'est pas un tableau, juste une référence)
  int8_t * restrict nbDecEnds; // nombre d'extrémités identifiées (décidées) dans le graphe racine
  couple * restrict linesEnds; // identifiants des extrémités
} root_graph_data;

typedef struct {
  int rootNode; // l'indice du nœud du graphe racine à utiliser comme voisin de n_u, ou bien un code d'erreur
  int neigh; // l'indice du nœud (dit n_u) choisi parmi les voisins communs de n_1 et n_2
} spec_case_ret;

static int GetNodeOutOf_(int nbNodes, int const setOfNodes[nbNodes],
    int nbInHole, int const nodesOfHole[nbInHole], bits_t inHole[])
/*
  Renvoie le premier élément de setOfNodes qui n'est pas dans
  nodesOfHole. Utilise le tableau de bits inSet pour plus d'efficacité :
  il doit être donné initialisé avec des zéros, et il est rendu avec
  seulement des zéros également.
*/
{
  for (int nIndex = 0; nIndex < nbInHole; ++nIndex) {
    bit_on(inHole, nodesOfHole[nIndex]);
  }
  int retNode = -1;
  for (int nIndex = 0; nIndex < nbNodes; ++nIndex) {
    if (!bit(inHole, setOfNodes[nIndex])) {
      retNode = setOfNodes[nIndex];
      break;
    }
  }
  for (int nIndex = 0; nIndex < nbInHole; ++nIndex) {
    bit_off(inHole, nodesOfHole[nIndex]);
  }
  return retNode;
}
#define GetNodeOutOf(nbNodes, setOfNodes, nodesOfHole, inHole) \
  GetNodeOutOf_(nbNodes, setOfNodes, array_len(nodesOfHole), nodesOfHole, inHole)

static spec_case_ret LineComponentSpecCase(graph const * restrict lineG, int lineNode1, int lineNode2,
    int nbNeighOfBoth, int neighOfBoth[restrict nbNeighOfBoth],
    bits_t isNeighOfOne[bitnslots(lineG->n)],
    bits_t isEnqueued[bitnslots(lineG->n)])
/*
  Détermine si un nœud-ligne de neighOfBoth forme un triangle avec
  lineNode1 et lineNode2 dans le graphe racine.

  - nbNeighOfBoth vaut soit 1 soit 2, c'est la taille de neighOfBoth, la
    liste des sommets adjacents à la fois à lineNode1 et lineNode2.
  - isNeighOfOne indique si les sommets sont voisins d'un des deux
    sommets.
  - isEnqueued est un tableau initialisé avec des zéros, utilisé pour
    faire un parcours en largeur.

  Renvoie un code donnant une information sur la première extrémité de
  neighOfBoth[0]=lineNode3 dans le graphe racine :
  - 0 si c'est l'extrémité commune à lineNode1 et lineNode2 ;
  - 1 si c'est l'autre extrémité de lineNode1 ;
  - -1 si on laisse à la suite de l'algorithme le soin de déterminer
    cette première extrémité ;
  - -2 si, tout compte fait, on n'a pas un graphe ligne, ou plusieurs
    graphes racines possibles.

  Dans le cas où on renvoie 0 ou 1, cela signifie que lineNode3 ne forme
  pas une clique avec les autres nœuds de neighOfBoth. Si on renvoie -1,
  lineNode3 sera de toute façon connecté à rootNode1 (comme si on avait
  renvoyé 0).
*/
{
  // calcule l'ordre (nombre de nœuds) de la composante connexe, en s’arrêtant à 7
  int queueBegin = 0, queueEnd = 1;
  int queueOfNeighbs[7] = { lineNode1 };
  int const orderLimit = array_len(queueOfNeighbs);
  bit_on(isEnqueued, lineNode1);
  while (queueBegin < queueEnd && queueEnd < orderLimit) {
    int lineNode = queueOfNeighbs[queueBegin];
    ++queueBegin;
    for (int neigh = 0; neigh < lineG->d[lineNode] && queueEnd < orderLimit; ++neigh) {
      int neighNode = lineG->L[lineNode][neigh];
      if (!bit(isEnqueued, neighNode)) {
         queueOfNeighbs[queueEnd] = lineG->L[lineNode][neigh];
         ++queueEnd;
         bit_on(isEnqueued, neighNode);
      }
    }
  }
  for (int queueIndex = 0; queueIndex < queueEnd; ++queueIndex) {
    bit_off(isEnqueued, queueOfNeighbs[queueIndex]);
  }
  int const compOrder = queueEnd;

  for (int candidate = 0; candidate < nbNeighOfBoth; ++candidate) {
    int const lineNode3 = neighOfBoth[candidate]; // choix de n_u (n_u est le nom donné à ce nœud dans l'article sur ILIGRA)
    int nbLn3Neighbs = 0, ln3Neighbs[3]; // voisins de n_u excluant lineNode1 et lineNode2
    for (int neigh = 0; neigh < lineG->d[lineNode3] && nbLn3Neighbs < 3; ++neigh) {
      int lineNode = lineG->L[lineNode3][neigh];
      if (lineNode != lineNode1 && lineNode != lineNode2) {
        ln3Neighbs[nbLn3Neighbs] = lineNode;
        ++nbLn3Neighbs;
      }
    }

    // Comment choisir n_x ? L'article ne donne aucune précision...

    // ici commencent les tests : on renvoie un code indiquant quelle est
    // la première extrémité de n_u=lineNode3 dans le graphe racine
    if (nbLn3Neighbs == 0) {
      if (nbNeighOfBoth == 1) {
        if (compOrder == 3) {
          return (spec_case_ret){ -2 }; // cas du triangle : pas de graphe racine unique
        } else if (compOrder >= 4) {
          return (spec_case_ret){ 0, candidate };
        }
      } else if (!GraphHasArc(lineG, lineNode3, neighOfBoth[1])) {
        if (compOrder == 4) {
          return (spec_case_ret){ 1, candidate };
        } else if (compOrder >= 5) {
          int const hole[] = { lineNode1, lineNode2, lineNode3, neighOfBoth[1] };
          int lineNode4 = GetNodeOutOf(compOrder, queueOfNeighbs, hole, isEnqueued);
          if (!bit(isNeighOfOne, lineNode4)) {
            return (spec_case_ret){ 1, candidate };
          }
        }
      }
    } else if (nbLn3Neighbs == 1) {
      if (nbNeighOfBoth == 1) {
        if (compOrder == 4) {
          return (spec_case_ret){ 1, candidate };
        } else if (compOrder >= 5) {
          int const hole[] = { lineNode1, lineNode2, lineNode3, ln3Neighbs[0] };
          int lineNode4 = GetNodeOutOf(compOrder, queueOfNeighbs, hole, isEnqueued);
          if (!bit(isNeighOfOne, lineNode4)) {
            return (spec_case_ret){ 1, candidate };
          }
        }
      } else if (!GraphHasArc(lineG, lineNode3, neighOfBoth[1])) {
        if (GraphHasArc(lineG, neighOfBoth[1], ln3Neighbs[0])) {
          if (compOrder == 5) {
            return (spec_case_ret){ 1, candidate };
          } else if (compOrder >= 6) {
            int const hole[] = { lineNode1, lineNode2, lineNode3, neighOfBoth[1], ln3Neighbs[0] };
            int lineNode4 = GetNodeOutOf(compOrder, queueOfNeighbs, hole, isEnqueued);
            if (!bit(isNeighOfOne, lineNode4)) {
              return (spec_case_ret){ 1, candidate };
            }
          }
        } else if (bit(isNeighOfOne, ln3Neighbs[0])) {
          return (spec_case_ret){ 1, candidate };
        }
      }
    } else if (nbLn3Neighbs == 2) {
      if (!GraphHasArc(lineG, ln3Neighbs[0], ln3Neighbs[1])) {
        if (nbNeighOfBoth == 1 || !GraphHasArc(lineG, neighOfBoth[0], neighOfBoth[1])) {
          return (spec_case_ret){ 1, candidate };
        }
      } else if (GraphHasArc(lineG, ln3Neighbs[0], ln3Neighbs[1]) &&
          ((GraphHasArc(lineG, lineNode1, ln3Neighbs[0]) && GraphHasArc(lineG, lineNode1, ln3Neighbs[1])) ||
            (GraphHasArc(lineG, lineNode2, ln3Neighbs[0]) && GraphHasArc(lineG, lineNode2, ln3Neighbs[1])))) {
        return (spec_case_ret){ 1, candidate };
      } else {
        if (nbNeighOfBoth == 1) {
          if (compOrder == 5) {
            return (spec_case_ret){ 1, candidate };
          } else if (compOrder >= 6) {
            int const hole[] = { lineNode1, lineNode2, lineNode3, ln3Neighbs[0], ln3Neighbs[1] };
            int lineNode4 = GetNodeOutOf(compOrder, queueOfNeighbs, hole, isEnqueued);
            if (!bit(isNeighOfOne, lineNode4)) {
              return (spec_case_ret){ 1, candidate };
            }
          }
        } else if (!GraphHasArc(lineG, neighOfBoth[0], neighOfBoth[1])) {
          if (compOrder == 6) {
            return (spec_case_ret){ 1, candidate };
          } else if (compOrder >= 7) {
            int const hole[] = { lineNode1, lineNode2, lineNode3, neighOfBoth[1], ln3Neighbs[0], ln3Neighbs[1] };
            int lineNode4 = GetNodeOutOf(compOrder, queueOfNeighbs, hole, isEnqueued);
            if (!bit(isNeighOfOne, lineNode4)) {
              return (spec_case_ret){ 1, candidate };
            }
          }
        }
      }
    }
  }
  return (spec_case_ret){ -1 }; // aucun cas correspondant : l'algorithme se débrouillera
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

  if (nbNeighOfBoth >= 1) {
    // indice dans neighOfBoth d'un nœud-ligne n_u qui serait incident à rootNode2 (plutôt qu'à rootNode1)
    int neigh = nbNeighOfBoth;
    if (nbNeighOfBoth <= 2) {
      // s'il n'y a qu'un ou deux voisins communs, n_u aurait au moins 5 voisins et ils sont tous
      // également voisins de lineNode1 ou lineNode2 (théorème 3)
      for (neigh = 0; neigh < nbNeighOfBoth; ++neigh) {
        int lineNode3 = neighOfBoth[neigh], nbNeigh = lineG->d[lineNode3];
        if (nbNeigh < 5) goto not_matching;
        for (int neigh2 = 0; neigh2 < lineG->d[lineNode3]; ++neigh2) {
          int lineNode4 = lineG->L[lineNode3][neigh2];
          if (!bit(isNeighOfOne, lineNode4)) {
            goto not_matching;
          }
        }
        break; // n_u trouvé
      not_matching: ;
      }
      if (neigh >= nbNeighOfBoth) { // n_u non trouvé : cas particulier
        spec_case_ret info = LineComponentSpecCase(lineG, lineNode1, lineNode2,
            nbNeighOfBoth, neighOfBoth, isNeighOfOne, bitsBufs[2]);
        if (info.rootNode == -2) {
          return false; // cas invalide
        } else if (info.rootNode >= 0) {
          neigh = info.neigh; // n_u choisi dans J
          firstEndFound(neighOfBoth[0], ((int[]){ rootNode1, rootNode2 }[info.rootNode]));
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
      int lineNode3 = neighOfBoth[neigh];
      if (data.nbDecEnds[lineNode3] == 0) { // un cas particulier a peut-être déjà décidé sa première extrémité
        firstEndFound(lineNode3, rootNode2);
      }
      bit_off(isNeighOfBoth, lineNode3); // on le retire de l'ensemble pour ne garder que la clique
      --nbNeighOfBoth;
      SWAP(neighOfBoth[neigh], neighOfBoth[nbNeighOfBoth]);
    }
  }
  // on réinitialise le tableau isNeighOfOne
  int const lnList[] = { lineNode1, lineNode2 };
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
    bit_on(isNeighOfBoth, lineNode2);
    for (int neigh = 0; neigh < lineG->d[lineNode1]; ++neigh) {
      int lineNode3 = lineG->L[lineNode1][neigh];
      if (!bit(isNeighOfBoth, lineNode3)) {
        specificNeigh[nbSpecificNeigh] = lineNode3;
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
