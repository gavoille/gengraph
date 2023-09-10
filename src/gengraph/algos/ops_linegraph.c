#include "algos.h"
#include "../util/misc.h"
#include "../conv.h"
#include <gengraph-cli/cli.h>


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
  if (rootG->sym) { // on confond symétrie et absence d'orientation, ce qui risque en fait de causer des plantages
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


static void LineComponentSpecCase(graph const * lineG, int lineNode1, int lineNode2, int nbNeighOfBoth, int neighOfBoth[])
/*
  Gère les cas particuliers de l'algorithme ILIGRA.
  Non encore implémenté...
*/
{
  CustomWarning("%s : cas non pris en charge.", GetCurInstrStr().s);
}

static bool RootOfComposedLineComponent(graph const * lineG, bool checkIsLineGraph,
    int nbDecEnds[], couple linesEnds[], int * nbRootNodes, int nodesBufs[][lineG->n], bits_t bitsBufs[][BITNSLOTS(lineG->n)],
    int const lineNode1)
/*
  Appelée par RootOfLineGraph() pour une composante connexe.
  N'alloue rien sur le tas. Renvoie faux si le graphe ne peut pas être un graphe ligne.
  La grosse partie consiste à traiter complètement le nœud-ligne donné en paramètre (lineNode1).
  Traiter un nœud-ligne consiste à déterminer quelle est son extrémité commune avec chacun de ses voisins.
  Ensuite, une boucle traite le reste de la composante connexe,
  car il est alors facile de traiter un nœud-ligne dont une extrémité est déjà décidée.
*/
{
  int nodesBufNum = 0;
  int nbHalfExamined = 0, * halfExamined = nodesBufs[nodesBufNum]; // liste des nœuds-lignes ayant nbDecEnds à 1
  ++nodesBufNum;
  #define firstEndFound(lineNodeExpr, end) \
    do { \
      int lineNode = lineNodeExpr; \
      halfExamined[nbHalfExamined] = lineNode, ++nbHalfExamined; \
      linesEnds[lineNode].i = end, nbDecEnds[lineNode] = 1; \
    } while (false)
  #define secondEndFound(lineNodeExpr, end) \
    do { \
      int lineNode = lineNodeExpr; \
      linesEnds[lineNode].j = end, nbDecEnds[lineNode] = 2; \
    } while (false)

  int const lineNode2 = lineG->L[lineNode1][0], // lineNode2 est un voisin de lineNode1
    rootNode1 = *nbRootNodes, rootNode2 = rootNode1 + 1;
  *nbRootNodes += 2;
  linesEnds[lineNode1] = (couple){ rootNode1, rootNode2 }; // lineNode1 est placé entre deux nouveaux nœuds
  nbDecEnds[lineNode1] = 2;
  firstEndFound(lineNode2, rootNode1);

  bits_t * isNeighOfOne = bitsBufs[0], // union des voisins de lineNode1 et de lineNode2
    * isNeighOfBoth = bitsBufs[1]; // intersection
  memset(bitsBufs, 0, 2 * sizeof(*bitsBufs));
  int nbNeighOfBoth = 0, * neighOfBoth = nodesBufs[nodesBufNum];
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
    int neigh = nbNeighOfBoth; // indice dans neighOfBoth d'un nœud-ligne qui serait incident à rootNode2 (plutôt qu'à rootNode1)
    if (nbNeighOfBoth <= 2) {
      // s'il n'y a que deux voisins communs, il aurait au moins 5 voisins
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
        break; // trouvé
      not_between_both1: ;
      }
      if (neigh >= nbNeighOfBoth) { // non trouvé : cas particulier
        LineComponentSpecCase(lineG, lineNode1, lineNode2, nbNeighOfBoth, neighOfBoth);
      }
    } else {
      // s'il y a au moins trois voisins communs, il ne serait connecté à aucun des autres voisins
      // communs à lineNode1 et lineNode2, qui forment une clique
      bits_t * isInClique = bitsBufs[2];
      memset(isInClique, 0, sizeof(*bitsBufs));
      int lineNode3 = neighOfBoth[0]; // on commence par étudier le premier
      bool firstIsInClique = false;
      for (int neigh2 = 0; neigh2 < lineG->d[lineNode3]; ++neigh2) {
        int lineNode4 = lineG->L[lineNode3][neigh2];
        if (BITTEST(isNeighOfBoth, lineNode4)) {
          firstIsInClique = true; // il est connecté à un autre voisin : il est dans la clique
          BITSET(isInClique, lineNode4); // on marque tous les nœuds de la clique
        }
      }
      if (!firstIsInClique) {
        neigh = 0; // trouvé
      } else {
        for (neigh = 1; neigh < nbNeighOfBoth; ++neigh) {
          if (!BITTEST(isInClique, neighOfBoth[neigh])) {
            break; // trouvé
          }
        }
      }
    }
    if (neigh < nbNeighOfBoth) { // trouvé
      int lineNode3 = neighOfBoth[neigh];
      firstEndFound(lineNode3, rootNode2);
      BITCLEAR(isNeighOfBoth, lineNode3); // on retire le nœud de l'ensemble pour ne garder que la clique
      --nbNeighOfBoth;
      SWAP(neighOfBoth[neigh], neighOfBoth[nbNeighOfBoth]);
    }
  }

  if (checkIsLineGraph) {
    if (!IsClique(lineG, neighOfBoth, nbNeighOfBoth)) {
      return false;
    }
    int nbSpecificNeigh = 0, * specificNeigh = nodesBufs[nodesBufNum]; // voisins de lineNode1 sans neighOfBoth et sans lineNode2
    BITSET(isNeighOfBoth, lineNode2);
    for (int neigh = 0; neigh < lineG->d[lineNode1]; ++neigh) {
      int lineNode3 = lineG->L[lineNode1][neigh];
      if (!BITTEST(isNeighOfBoth, lineNode3)) {
        specificNeigh[nbSpecificNeigh] = lineNode3;
        ++nbSpecificNeigh;
      }
    }
    if (!IsClique(lineG, specificNeigh, nbSpecificNeigh)) {
      return false;
    }
  }
  for (int neigh = 0; neigh < nbNeighOfBoth; ++neigh) {
    firstEndFound(neighOfBoth[neigh], rootNode1); // les voisins communs restants sont incidents à rootNode1
  }

  while (nbHalfExamined > 0) { // traite le reste de la composante connexe
    --nbHalfExamined;
    int const lineNode3 = halfExamined[nbHalfExamined], newRootNode = *nbRootNodes;
    ++*nbRootNodes; // pour un nœud-ligne avec déjà une extrémité, on crée l'autre extrémité
    secondEndFound(lineNode3, newRootNode);
    int * touchedNeigh = nodesBufs[nodesBufNum], nbTouchedNeigh = 0;
    for (int neigh = 0; neigh < lineG->d[lineNode3]; ++neigh) {
      int lineNode4 = lineG->L[lineNode3][neigh]; // chaque nœud-ligne voisin a une nouvelle extrémité connue
      if (nbDecEnds[lineNode4] == 0) {
        firstEndFound(lineNode4, newRootNode);
      } else if (nbDecEnds[lineNode4] == 1 && linesEnds[lineNode3].i != linesEnds[lineNode4].i) {
        secondEndFound(lineNode4, newRootNode);
      } else {
        continue;
      }
      if (checkIsLineGraph) {
        touchedNeigh[nbTouchedNeigh] = lineNode4;
        ++nbTouchedNeigh;
      }
    }
    if (checkIsLineGraph && !IsClique(lineG, touchedNeigh, nbTouchedNeigh)) {
      return false;
    }
    while (nbHalfExamined > 0 && nbDecEnds[halfExamined[nbHalfExamined - 1]] != 1) {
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
  typedef int ints_for_nodes[lineG->n];
  typedef bits_t bits_for_nodes[BITNSLOTS(lineG->n)];
  NALLOC(ints_for_nodes, nodesBufs, checkIsLineGraph ? 3 : 2);
  NALLOC(bits_for_nodes, bitsBufs, 3); // pour plus de simplicité, on alloue tous les tableaux d'un coup
  graph * rootG = NULL;
  int nbRootNodes = 0;
  NALLOC0(int, nbDecEnds, lineG->n); // nombre d'extrémités identifiées (décidées) dans le graphe racine
  NALLOC0(couple, linesEnds, lineG->n); // identifiants des extrémités
  for (int lineNode = 0; lineNode < lineG->n; ++lineNode) {
    if (nbDecEnds[lineNode] >= 2) { // nœud-ligne déjà traité
    } else if (lineG->d[lineNode] <= 0) { // nœud-ligne isolé
      nbDecEnds[lineNode] = 2;
      linesEnds[lineNode] = (couple){ nbRootNodes, nbRootNodes + 1 };
      nbRootNodes += 2;
    } else {
      bool isLineGraph = RootOfComposedLineComponent(lineG, checkIsLineGraph, nbDecEnds, linesEnds, &nbRootNodes,
          nodesBufs, bitsBufs, lineNode);
      if (!isLineGraph) {
        goto let_it_free;
      }
    }
  }
  rootG = Edges2Graph(nbRootNodes, lineG->n, linesEnds);
let_it_free:
  free(bitsBufs);
  free(nodesBufs);
  free(linesEnds);
  return rootG;
}
