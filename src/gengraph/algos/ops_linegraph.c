#include "algos.h"
#include "exploration.h"
#include "../util/sort.h"
#include "../conv.h"


typedef struct {
  graph const * restrict lineG;
  bool checkIsLineGraph; // vérifier si le graphe est bien un graphe ligne
  int nbRootNodes; // nombre de sommets dans le graphe racine
  int8_t * restrict nbDecEnds; // nombre d'extrémités identifiées (décidées) dans le graphe racine
  couple * restrict linesEnds; // pour chaque nœud-ligne, l'arête correspondante dans le graphe racine
  int * restrict halfExamined; // file des nœuds-lignes ayant nbDecEnds à 1
  int beginHalfExamined, endHalfExamined;
  param_bfs * bfs_info;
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
  bits_t otherBitBuf[], param_bfs * bfs_info)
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

  } else if (nbNeighOfBoth == 2 && GraphHasArc(lineG, neighOfBoth[0], neighOfBoth[1]) != 0) {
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
  bfs_info->vmax = 7;
  bfs(lineG, lineNode1, bfs_info);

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
        GraphHasArc(lineG, neighOfBoth[1 - candidate], neighLn3[0]) == 0) {
      // l'autre candidat n'est pas voisin : triangle
      return candidate;
    }
    if (nbNeighLn3 == 2) { // deux autres voisins
      int lineNode4 = neighLn3[0], lineNode5 = neighLn3[1];
      if (lineG->d[lineNode4] > lineG->d[lineNode5]) {
        swap(&lineNode4, &lineNode5);
      }
      if (GraphHasArc(lineG, lineNode4, lineNode5) == 0 ||
          (GraphHasArc(lineG, lineNode1, lineNode4) != 0) == (GraphHasArc(lineG, lineNode1, lineNode5) != 0)) {
        // les deux nœuds ne sont pas liés, ou forment un triangle avec un des deux premiers : triangle
        return candidate;
      }
    }
    if (nbNeighLn3 >= 1) {
      // dernier cas : une propriété sur les nœuds non étudiés peut faire du candidat un gagnant
      int hole[6] = { lineNode1, lineNode2 }, holeLen = 2;
      hm_memcpy(hole + holeLen, neighOfBoth, nbNeighOfBoth);
      holeLen += nbNeighOfBoth;
      hm_memcpy(hole + holeLen, neighLn3, nbNeighLn3);
      holeLen += nbNeighLn3;
      if (!OtherNeighOfOne(bfs_info->n, bfs_info->queue, holeLen, hole, isNeighOfOne)) {
        return candidate;
      }
    }
  }

  return nbNeighOfBoth;
}


static void NewEndFound(root_graph_data * data, int lineNode, int rootNode)
/* Définit rootNode comme nouvelle extrémité de lineNode. */
{
  assert(data->nbDecEnds[lineNode] < 2);
  if (data->nbDecEnds[lineNode] == 0) {
    data->halfExamined[data->endHalfExamined] = lineNode;
    ++data->endHalfExamined;
    data->linesEnds[lineNode].i = rootNode;
    data->nbDecEnds[lineNode] = 1;
  } else {
    data->linesEnds[lineNode].j = rootNode;
    data->nbDecEnds[lineNode] = 2;
  }
}

static void CreateEndForDeg(root_graph_data * data, int lineNode, int value)
/*
  Si le degré de lineNode est value, lui crée une nouvelle extrémité.
  Cela sert à traiter en O(1) les nœuds racines de degré 1.
*/
{
  if (data->lineG->d[lineNode] == value) {
    NewEndFound(data, lineNode, data->nbRootNodes);
    ++data->nbRootNodes;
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

  int lineNode2 = lineG->L[lineNode1][0]; // voisin de lineNode1 ayant le plus petit degré
  if (data->nbDecEnds[lineNode2] >= 2) {
    return false; // pas de place pour une extrémité commune avec lineNode1 : pas un graphe ligne
  }
  for (int neigh = 1; neigh < lineG->d[lineNode1]; ++neigh) {
    int lineNode3 = lineG->L[lineNode1][neigh];
    if (data->nbDecEnds[lineNode3] >= 2) {
      return false;
    } else if (lineG->d[lineNode3] < lineG->d[lineNode2]) {
      lineNode2 = lineNode3;
    }
  }

  int const firstRootNode = data->nbRootNodes;
  ++data->nbRootNodes;
  NewEndFound(data, lineNode1, firstRootNode); // lineNode1 et lineNode2 sont tous les deux connectés à un nouveau nœud
  NewEndFound(data, lineNode2, firstRootNode);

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
      nbNeighOfBoth, neighOfBoth, isNeighOfBoth, isNeighOfOne, bitsBufs[2], data->bfs_info);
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
  CreateEndForDeg(data, lineNode1, nbNeighOfBoth + 1);
  CreateEndForDeg(data, lineNode2, nbNeighOfBoth + 1);
  for (int neigh = 0; neigh < nbNeighOfBoth; ++neigh) {
    int lineNode3 = neighOfBoth[neigh]; // les voisins communs restants sont incidents à firstRootNode
    NewEndFound(data, lineNode3, firstRootNode);
    CreateEndForDeg(data, lineNode3, nbNeighOfBoth + 1);
    bit_off(isNeighOfBoth, lineNode3); // remet tout à zéro
  }

  return true;
}


static bool CreateSecondEnd(root_graph_data * data, int lineNode1, int touchedNeigh[restrict data->lineG->n])
/*
  Crée la seconde extrémité de lineNode1, en ayant déterminé tous les
  nœuds-lignes incidents. Renvoie faux si le graphe ne peut pas être un
  graphe ligne.
*/
{
  assert(data->nbDecEnds[lineNode1] == 1);

  graph const * lineG = data->lineG;

  int const newRootNode = data->nbRootNodes; // création d'un nouveau nœud racine
  ++data->nbRootNodes;
  NewEndFound(data, lineNode1, newRootNode);

  int nbTouchedNeigh = 0;
  for (int neigh = 0; neigh < lineG->d[lineNode1]; ++neigh) {
    int lineNode2 = lineG->L[lineNode1][neigh]; // chaque nœud-ligne voisin a une nouvelle extrémité connue
    if (data->nbDecEnds[lineNode2] == 0 ||
        (data->nbDecEnds[lineNode2] == 1 && data->linesEnds[lineNode1].i != data->linesEnds[lineNode2].i)) {
      NewEndFound(data, lineNode2, newRootNode); // sauf s'il avait déjà une extrémité en commun
      touchedNeigh[nbTouchedNeigh] = lineNode2;
      ++nbTouchedNeigh;
    } else if (data->linesEnds[lineNode1].i != data->linesEnds[lineNode2].i &&
        data->linesEnds[lineNode1].i != data->linesEnds[lineNode2].j) {
      return false; // le voisin a ses deux extrémités déterminées mais aucune en commun
    }
  }

  if (data->checkIsLineGraph && !IsClique(lineG, nbTouchedNeigh, touchedNeigh)) {
    return false;
  }

  for (int neigh = 0; neigh < nbTouchedNeigh; ++neigh) {
    CreateEndForDeg(data, touchedNeigh[neigh], nbTouchedNeigh);
  }

  return true;
}


static bool ProcessHalfExamined(root_graph_data * data, int touchedNeigh[restrict data->lineG->n])
/*
  Traite les nœuds-lignes se trouvant dans la file halfExamined, en
  créant leur seconde extrémité s'ils ne l'ont pas encore. Renvoie faux
  si le graphe n'est pas un graphe ligne.
*/
{
  while (data->beginHalfExamined < data->endHalfExamined) {
    int lineNode = data->halfExamined[data->beginHalfExamined];
    if (data->nbDecEnds[lineNode] == 1) {
      bool isLineGraph = CreateSecondEnd(data, lineNode, touchedNeigh);
      if (!isLineGraph) {
        return false;
      }
    }
    ++data->beginHalfExamined;
  }
  return true;
}


static int * GetNodesSorted(graph const * G)
/*
  Fournit la liste des sommets de G triés par degré croissant en O(n),
  en faisant un tri par comptage. Échoue si un degré est supérieur ou
  égal à G->n.
*/
{
  NALLOC0(int, degCounts, G->n);
  for (int lineNode = 0; lineNode < G->n; ++lineNode) {
    int deg = G->d[lineNode];
    if (deg >= G->n) {
      FatalError(GGERR_NOT_SIMPLE_UNDIRECTED_GRAPH);
    }
    ++degCounts[deg];
  }

  NALLOC(int, degIndices, G->n);
  int degIndex = 0;
  for (int deg = 0; deg < G->n; ++deg) {
    degIndices[deg] = degIndex;
    degIndex += degCounts[deg];
  }

  NALLOC(int, lineNodesSorted, G->n);
  for (int lineNode = 0; lineNode < G->n; ++lineNode) {
    int * degIndex = &degIndices[G->d[lineNode]];
    lineNodesSorted[*degIndex] = lineNode;
    ++*degIndex;
  }

  free(degCounts);
  free(degIndices);

  return lineNodesSorted;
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
  bool isLineGraph;
  root_graph_data data = { lineG, checkIsLineGraph, .bfs_info = new_param_bfs() };
  ALLOC0(data.nbDecEnds, lineG->n);
  ALLOC(data.linesEnds, lineG->n);
  ALLOC(data.halfExamined, lineG->n);
  data.bfs_info->clean = 1;

  // pour plus de simplicité, on alloue tous les tableaux d'un coup
  typedef bits_t bits_for_nodes[bitnslots(lineG->n)];
  NALLOC(int, nodesBuf, lineG->n);
  NALLOC0(bits_for_nodes, bitsBufs, 3);

  // on essaie d'optimiser en commençant par traiter les sommets de petit degré
  int * lineNodesSorted = GetNodesSorted(lineG);
  long degSum = 0;
  for (int lineNode = 0; lineNode < lineG->n; ++lineNode) {
    degSum += lineG->d[lineNode];
  }

  int threshDeg = ceil(pow((double)degSum / lineG->n, .6));
  for (int index = 0; index < lineG->n; ++index) {
    int lineNode = lineNodesSorted[index],
      deg = lineG->d[lineNode];
    if (data.nbDecEnds[lineNode] >= 2) { // nœud-ligne déjà traité
    } else if (deg <= 0) { // nœud-ligne isolé
      data.nbDecEnds[lineNode] = 2;
      data.linesEnds[lineNode] = (couple){ data.nbRootNodes, data.nbRootNodes + 1 };
      data.nbRootNodes += 2;
    } else if (deg >= threshDeg) {
      break; // tous les sommets restants ont un grand degré
    } else if (data.nbDecEnds[lineNode] == 0) {
      isLineGraph = CreateFirstEnd(&data, lineNode, nodesBuf, bitsBufs);
      if (!isLineGraph) {
        goto let_it_free;
      }
    }
  }
  isLineGraph = ProcessHalfExamined(&data, nodesBuf);
  if (!isLineGraph) {
    goto let_it_free;
  }

  for (int index = 0; index < lineG->n; ++index) {
    int lineNode = lineNodesSorted[index];
    if (data.nbDecEnds[lineNode] == 0) {
      bool isLineGraph =
          CreateFirstEnd(&data, lineNode, nodesBuf, bitsBufs) &&
            ProcessHalfExamined(&data, nodesBuf);
      if (!isLineGraph) {
        goto let_it_free;
      }
    }
  }

  rootG = Edges2Graph(data.nbRootNodes, lineG->n, data.linesEnds);

let_it_free:
  free(lineNodesSorted);
  free(nodesBuf);
  free(bitsBufs);
  free(data.nbDecEnds);
  free(data.linesEnds);
  free(data.halfExamined);
  free_param_bfs(data.bfs_info);

  return rootG;
}
