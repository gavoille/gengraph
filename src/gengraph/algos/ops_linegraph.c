#include "algos.h"
#include "exploration.h"
#include "../comput/sort.h"
#include "../graph.h"


typedef struct {
  graph const * restrict lineG;
  bool checkIsLineGraph; // vérifier si le graphe est bien un graphe ligne
  int nbRootNodes; // nombre de sommets dans le graphe racine
  int8_t * restrict nbDecEnds; // nombre d'extrémités identifiées (décidées) dans le graphe racine
  couple * restrict linesEnds; // pour chaque nœud-ligne, l'arête correspondante dans le graphe racine
  int * restrict halfExamined; // file des nœuds-lignes ayant nbDecEnds à 1
  int beginHalfExamined, endHalfExamined;
  int * restrict nbUsedNeighs; // pour chaque nœud-ligne, le nombre de voisins utilisés
  param_bfs * bfsInfo;
} root_graph_data;


static bool OtherNeighOfOne(int queueLen, int const queue[queueLen],
  int holeLen, int const hole[holeLen], bits_t isNeighOfOne[])
/*
  Indique si le premier élément de queue qui n'est pas dans hole a son
  bit à vrai dans isNeighOfOne. Si queueLen <= holeLen, on renvoie faux
  parce qu'on suppose alors que tous les éléments de hole se trouvent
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

static int GetTriangleLineNode(graph const * restrict lineG, int lineNode1, int lineNode2,
  int nbNeighOfBoth, int neighOfBoth[nbNeighOfBoth], bits_t isNeighOfBoth[], bits_t isNeighOfOne[],
  bits_t otherBitBuf[], param_bfs * bfsInfo)
/*
  L'une des parties les plus compliquées de l'algorithme consiste à
  déterminer si, au sein de neighOfBoth (les voisins communs à lineNode1
  et lineNode2), il y a un nœud-ligne qui doit former un triangle avec
  lineNode1 et lineNode2 dans le graphe racine, et donc n'est pas
  incident à firstRootNode contrairement à tous les autres. Ce
  nœud-ligne particulier est nommé n_u dans l'article sur ILIGRA. Les
  numéros entre parenthèses font référence aux puces du théorème 3 de
  notre article.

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
    }
    int result;
    for (result = 1; result < nbNeighOfBoth; ++result) {
      if (!bit(isInClique, neighOfBoth[result])) {
        break;
      }
    }
    for (int neigh = 0; neigh < lineG->d[lineNode3]; ++neigh) {
      bit_off(isInClique, lineG->L[lineNode3][neigh]); // remet à zéro
    }
    return result; // n_u trouvé ou non

  } else if (nbNeighOfBoth == 2 && GraphArcsFromTo(lineG, neighOfBoth[0], neighOfBoth[1]) != 0) {
    // deux voisins communs mais adjacents : triangle impossible (1)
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
        // il y a un voisin connecté à ni lineNode1 ni lineNode2 : triangle impossible (2)
        return nbNeighOfBoth == 2 ? 1 - candidate : nbNeighOfBoth;
        // s'il y a un autre candidat, il faut donc le choisir (3f)
      }
    }
    if (lineG->d[lineNode3] >= 5) {
      // il y a au moins trois autres voisins connectés à soit lineNode1 soit lineNode2 : triangle (3a)
      return candidate;
    }
  }
  // ici, chaque voisin commun a au maximum deux autres voisins

  // parcours en largeur pour capturer jusqu'à 7 sommets de la composante connexe
  bfsInfo->vmax = 7;
  bfs(lineG, lineNode1, bfsInfo);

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
        GraphArcsFromTo(lineG, neighOfBoth[1 - candidate], neighLn3[0]) == 0) {
      // l'autre candidat n'est pas voisin : triangle (3e)
      return candidate;
    }
    if (nbNeighLn3 == 2) { // deux autres voisins
      int lineNode4 = neighLn3[0], lineNode5 = neighLn3[1];
      if (GraphArcsFromTo(lineG, lineNode4, lineNode5) == 0 ||
          (GraphArcsFromTo(lineG, lineNode1, lineNode4) != 0) ==
            (GraphArcsFromTo(lineG, lineNode1, lineNode5) != 0)) {
        // les deux nœuds ne sont pas liés (3b), ou forment un triangle avec un des deux premiers (3c) : triangle
        return candidate;
      }
    }
    // dernier cas : une propriété sur les nœuds non étudiés peut faire du candidat un gagnant (3d)
    int hole[6] = { lineNode1, lineNode2 }, holeLen = 2;
    hm_memcpy(hole + holeLen, neighOfBoth, nbNeighOfBoth);
    holeLen += nbNeighOfBoth;
    hm_memcpy(hole + holeLen, neighLn3, nbNeighLn3);
    holeLen += nbNeighLn3;
    if (!OtherNeighOfOne(bfsInfo->n, bfsInfo->queue, holeLen, hole, isNeighOfOne)) {
      return candidate;
    }
  }

  return nbNeighOfBoth;
}


static void AssignNewEnd(root_graph_data * data, int lineNode, int rootNode, int usedNeighs)
/*
  Définit rootNode comme nouvelle extrémité de lineNode. Si le
  nœud-ligne n'avait qu'une seule extrémité, il est ajouté à la file, à
  moins que tous ses voisins aient déjà été utilisés : dans ce cas, son
  autre extrémité est immédiatement créée, ce qui permet de traiter en
  O(1) les nœuds racines de degré 1.
*/
{
  assert(data->nbDecEnds[lineNode] < 2);
  data->nbUsedNeighs[lineNode] += usedNeighs;
  if (data->nbDecEnds[lineNode] == 0) {
    data->linesEnds[lineNode].i = rootNode;
    if (data->nbUsedNeighs[lineNode] == data->lineG->d[lineNode]) {
      data->linesEnds[lineNode].j = data->nbRootNodes;
      data->nbDecEnds[lineNode] = 2;
      ++data->nbRootNodes;
    } else {
      data->nbDecEnds[lineNode] = 1;
      data->halfExamined[data->endHalfExamined] = lineNode;
      ++data->endHalfExamined;
    }
  } else {
    data->linesEnds[lineNode].j = rootNode;
    data->nbDecEnds[lineNode] = 2;
  }
}


static bool CreateFirstEnd(root_graph_data * data, int const lineNode1,
  int neighOfBoth[restrict data->lineG->n], bits_t bitsBufs[][bitnslots(data->lineG->n)])
/*
  Crée la première extrémité de lineNode1, en ayant déterminé tous les
  nœuds-lignes incidents. Renvoie faux si le graphe ne peut pas être un
  graphe ligne. N'alloue rien sur le tas. bitsBufs est initialement
  rempli de zéros, et l'est également à la fin.
*/
{
  assert(data->nbDecEnds[lineNode1] == 0 && data->lineG->d[lineNode1] > 0);

  graph const * lineG = data->lineG;

  int const lineNode2 = lineG->L[lineNode1][0]; // voisin arbitraire de lineNode1
  bits_t * restrict isNeighOfOne = bitsBufs[0], // union des voisins de lineNode1 et de lineNode2
    * restrict isNeighOfBoth = bitsBufs[1]; // intersection
  int nbNeighOfBoth = 0;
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

  int indexOfSpecial = GetTriangleLineNode(lineG, lineNode1, lineNode2,
      nbNeighOfBoth, neighOfBoth, isNeighOfBoth, isNeighOfOne, bitsBufs[2], data->bfsInfo);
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

  if (data->checkIsLineGraph && !IsClique(lineG, nbNeighOfBoth, neighOfBoth)) {
    return false;
  }
  int const firstRootNode = data->nbRootNodes; // le premier nœud racine de la composante connexe
  ++data->nbRootNodes;
  AssignNewEnd(data, lineNode1, firstRootNode, nbNeighOfBoth + 1); // on y connecte les nœuds-lignes de la clique
  AssignNewEnd(data, lineNode2, firstRootNode, nbNeighOfBoth + 1);
  for (int neigh = 0; neigh < nbNeighOfBoth; ++neigh) {
    int lineNode3 = neighOfBoth[neigh];
    AssignNewEnd(data, lineNode3, firstRootNode, nbNeighOfBoth + 1);
    bit_off(isNeighOfBoth, lineNode3); // remet tout à zéro
  }

  return true;
}


static bool CreateSecondEnd(root_graph_data * data, int lineNode1, int cliqueNeighs[restrict data->lineG->n],
  bits_t otherClique[restrict bitnslots(data->lineG->n * 2)])
/*
  Crée la seconde extrémité de lineNode1, en ayant déterminé tous les
  nœuds-lignes incidents. Renvoie faux si le graphe ne peut pas être un
  graphe ligne.
*/
{
  assert(data->nbDecEnds[lineNode1] == 1);

  graph const * lineG = data->lineG;

  int nbCliqueNeighs = 0;
  for (int neigh = 0; neigh < lineG->d[lineNode1]; ++neigh) {
    int lineNode2 = lineG->L[lineNode1][neigh]; // chaque nœud-ligne voisin ayant une extrémité non décidée est ajouté à la clique
    if (data->nbDecEnds[lineNode2] == 0) {
      cliqueNeighs[nbCliqueNeighs] = lineNode2;
      ++nbCliqueNeighs;
    } else if (data->nbDecEnds[lineNode2] == 1 && data->linesEnds[lineNode1].i != data->linesEnds[lineNode2].i) {
      // sauf s'il avait déjà une extrémité en commun
      if (bit(otherClique, data->linesEnds[lineNode2].i)) {
        return false; // un autre nœud sélectionné déjà dans une clique en commun avec lineNode2
      }
      bit_on(otherClique, data->linesEnds[lineNode2].i);
      cliqueNeighs[nbCliqueNeighs] = lineNode2;
      ++nbCliqueNeighs;
    }
  }

  if (data->checkIsLineGraph && !IsClique(lineG, nbCliqueNeighs, cliqueNeighs)) {
    return false;
  }

  int const newRootNode = data->nbRootNodes; // création d'un nouveau nœud racine
  ++data->nbRootNodes;
  AssignNewEnd(data, lineNode1, newRootNode, nbCliqueNeighs); // on y connecte les nœuds-lignes de la clique
  for (int neigh = 0; neigh < nbCliqueNeighs; ++neigh) {
    int lineNode2 = cliqueNeighs[neigh];
    if (data->nbDecEnds[lineNode2] == 1) {
      bit_off(otherClique, data->linesEnds[lineNode2].i);
    }
    AssignNewEnd(data, lineNode2, newRootNode, nbCliqueNeighs);
    if (data->nbDecEnds[lineNode2] == 2 && data->nbUsedNeighs[lineNode2] != lineG->d[lineNode2]) {
      return false;
    }
  }

  return true;
}


static bool ProcessHalfExamined(root_graph_data * data, int touchedNeigh[restrict data->lineG->n],
  bits_t otherClique[restrict bitnslots(data->lineG->n * 2)])
/*
  Traite les nœuds-lignes se trouvant dans la file halfExamined, en
  créant leur seconde extrémité s'ils ne l'ont pas encore. Renvoie faux
  si le graphe n'est pas un graphe ligne.
*/
{
  while (data->beginHalfExamined < data->endHalfExamined) {
    int lineNode = data->halfExamined[data->beginHalfExamined];
    if (data->nbDecEnds[lineNode] == 1) {
      bool isLineGraph = CreateSecondEnd(data, lineNode, touchedNeigh, otherClique);
      if (!isLineGraph) {
        return false;
      }
    }
    ++data->beginHalfExamined;
  }
  return true;
}


static root_graph Graph2EdgesWithAssoc(int n, int m, couple const * E)
/* Comme Graph2Edges(), mais remplit en plus le champ "assoc". */
{
  graph * G = new_graph(n);
  DegreesZero(G);
  for (int e = 0; e < m; ++e) {
    ++G->d[E[e].i];
    ++G->d[E[e].j];
  }
  root_graph data;
  ALLOC(data.assoc, n);
  for (int v = 0; v < n; ++v) {
    ALLOC(G->L[v], G->d[v]);
    ALLOC(data.assoc[v], G->d[v]);
  }
  DegreesZero(G);
  for (int e = 0; e < m; ++e) {
    int i = E[e].i;
    data.assoc[i][G->d[i]] = e;
    AddEdge(G, i, E[e].j);
  }
  G->m = m;
  data.G = G;
  return data;
}


root_graph RootOfLineGraph(graph const * lineG, bool checkIsLineGraph)
/*
  Renvoie le graphe racine d'un graphe ligne simple et non orienté, s'il
  en existe un et un seul.

  Définition du graphe racine :
  - Chaque nœud (dit nœud-ligne) de lineG devient une arête dans le
    graphe rootG renvoyé et réciproquement.
  - Chaque nœud voisin dans lineG devient une arête ayant une extrémité
    en commun dans rootG et réciproquement.
  - Il n'y a pas de nœud isolé dans rootG.

  L'algorithme utilisé est ILIGRA (Inverse LIne GRaph Algorithm).
  Complexité temporelle : O(n) s'il n'est pas nécessaire de vérifier que
  le graphe est un graphe ligne, sinon O(n+m).
*/
{
  assert(lineG != NULL);
  if (!lineG->sym || (checkIsLineGraph && !GraphIsSimple(lineG))) {
    FatalError(GGERR_NOT_SIMPLE_UNDIRECTED_GRAPH);
  }

  root_graph result = {};
  root_graph_data data = { .lineG = lineG, .checkIsLineGraph = checkIsLineGraph, .bfsInfo = new_param_bfs() };
  ALLOC0(data.nbDecEnds, lineG->n);
  ALLOC(data.linesEnds, lineG->n);
  ALLOC(data.halfExamined, lineG->n);
  ALLOC0(data.nbUsedNeighs, lineG->n);
  data.bfsInfo->clean = 1;

  // pour plus de simplicité, on alloue tous les tableaux d'un coup
  typedef bits_t bits_for_nodes[bitnslots(lineG->n)];
  NALLOC(int, nodesBuf, lineG->n);
  NALLOC0(bits_for_nodes, bitsBufs, 3);

  for (int lineNode = 0; lineNode < lineG->n; ++lineNode) {
    if (lineG->d[lineNode] <= 0) { // nœud-ligne isolé
      data.nbDecEnds[lineNode] = 2;
      data.linesEnds[lineNode] = (couple){ data.nbRootNodes, data.nbRootNodes + 1 };
      data.nbRootNodes += 2;
    } else if (data.nbDecEnds[lineNode] == 0) {
      bool isLineGraph =
          CreateFirstEnd(&data, lineNode, nodesBuf, bitsBufs) &&
            ProcessHalfExamined(&data, nodesBuf, bitsBufs[0]); // bitsBufs[0] pas assez grand, on empiète sur bitsBufs[1]
      if (!isLineGraph) {
        goto let_it_free;
      }
    }
  }

  result = Graph2EdgesWithAssoc(data.nbRootNodes, lineG->n, data.linesEnds);

let_it_free:
  free(nodesBuf);
  free(bitsBufs);
  free(data.nbDecEnds);
  free(data.linesEnds);
  free(data.halfExamined);
  free(data.nbUsedNeighs);
  free_param_bfs(data.bfsInfo);

  return result;
}
