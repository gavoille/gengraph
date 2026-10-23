#include "path.h"
#include "algos.h"
#include "exploration.h"


path *new_path(graph const* G, int* L, int k)
/*
  Créer un chemin d'un graphe G, défini par une liste L de k sommets
  de G. Attention, le champ P du chemin renvoyé est utilisé en
  interne. Il ne faut pas détruire P après cet appel. P sera libéré
  par free_path(). Si L=NULL, alors le champ P de taille k est
  alloué, et le champ n=0. C'est une façon de créer un chemin vide
  d'au plus k sommets. Le champ GRAPH.V, de taille G->n, est initialisé
  suivant L (si L<>NULL), ou bien à -1 (si L=NULL).
*/
{
  if(G==NULL) return NULL;

  NALLOCO(path,P,{}); // P=nouveau chemin qui sera renvoyé
  ALLOCZ(P->V,G->n,-1);

  if(L){
    for(int i=0;i<k;++i) P->V[L[i]]=i;
    P->P=L;
    P->n=k;
  }
  else{
    ALLOC(P->P,k);
  }

  return P;
}

void free_path(path* P)
{
  if(P==NULL) return;
  free(P->P);
  free(P->V);
  free(P->aux);
  free(P);
}


int NextPath(graph const* G, path* P, int j)
/*
  Cette fonction (récursive) permet de trouver tous les chemins
  simples entre deux sommets. Plus précisément, on met à jour le
  chemin P de sorte qu'on trouve un nouveau chemin allant du j-ème
  sommet de P au dernier tout en évitant la première partie du chemin
  allant du premier sommet de P au j-ème. Si un tel chemin a pu être
  trouvé on renvoie 1, sinon on renvoie 0. On met j=-1 s'il s'agit de
  la création d'un chemin de P->P[0] à P->P[1].

  On l'utilise comme ceci:

    path *P=new_path(G,NULL,G->n); // crée un chemin vide P mais avec G->n sommets possibles
    P->P[0]=x; // origine du chemin
    P->P[1]=y; // destination du chemin, y=x possible
    if(NextPath(G,P,-1)==0){ ... } // crée le premier chemin, =0 s'il n'y en a pas
    do{ // traitement du chemin P
      ...
    }while(NextPath(G,P,0); // tantqu'il existe un nouveau chemin P
    free_path(P); // libère le chemin P

  Plus précisément, étant donnés un chemin P=x-...-v_j-...-y du graphe
  G et un sommet v_j du chemin (v_j=j-ème sommet du chemin), la
  fonction tente de compléter P par un autre chemin de v_j à y évitant
  x-...-v_(j-1). Si ce chemin à été trouvé, alors la partie de v_j à y
  de P est mise à jour et on renvoie 1. Sinon, le chemin est coupé
  après v_j et on renvoie 0. Dans tous les cas P est un chemin à jour
  de G. Si j<0, alors on initialise P par un chemin allant de
  x=P->P[0] à y=P->P[1].

  Algorithme: on essaye d'améliorer en premier le sous-chemin de
  v_{j+1} à y (récursivement). Si cela n'est pas possible, on calcule
  un nouveau chemin de v_j à y passant par un autre voisin v de v_j
  (autre que v_{j+1}) et évitant le chemin x-...-v_j. On passe en
  revue ainsi tous les voisins v de v_j qui ne sont pas dans
  P[0]...P[j]. Si aucun des voisins ne possède un tel chemin, c'est
  qu'il y en a plus et on retourne 0.

  Comme il faut tester les voisins v de v_j qu'une seule fois (pour un
  chemin P[0]...P[j] donné), on utilise le champ aux[v_j][i] de P qui
  donne le i-ème voisin libre de v_j avec la convention que
  aux[v_j][0] est le nombre de voisins encore possibles.

  Effet de bord: P est mis à jour.
*/
{
  assert((P!=NULL)&&(G!=NULL));
  param_bfs *p;
  int i,x,y,u,v,n;

  if(j<0){ // initialisation du premier chemin
    n=G->n;
    if(P->aux==NULL) ALLOC2(P->aux,n,n);
    for(u=0;u<n;P->V[u++]=-1); // vide le chemin
    x=P->P[0];
    y=P->P[1];
    if((x<0)||(y<0)||(x>=n)||(y>=n)){ P->n=0; p=NULL; goto fin_0; } // sommets inexistant
    p=bfs(G,x,NULL); // calcule le chemin
    i=p->D[y];
    if(i<0){
      P->V[x]=0; // x est en première position dans P
      P->n=1;
      goto fin_0;
    }
    // on initialise aux[x] et aux[y] qu'une seule fois
    P->aux[y][0]=0;
    j=-1; // pour que la longueur soit correcte
    goto fin_1;
  }

  n=P->n;

  if(j+1==n) return 0; // si x=y, alors pas de prochain chemin
  if(NextPath(G,P,j+1)) return 1; // c'est le NextPath à partir du voisin de v_j

  /* Ici on ne peut pas augmenter v_(j+1)...y. Donc, il faut calculer
     un premier chemin depuis le prochain voisin v disponible de u=v_j
     et y qui évite x=P[0]-...-P[j]. Si cela ne marche pas avec le
     voisin v, il faut essayer le suivant, etc. */

  // efface depuis P la fin du chemin P[j+1]...P[n-1]
  // pour ne garder que P[0]...P[j]
  for(i=j+1;i<n;++i) P->V[P->P[i]]=-1;

  // rem: ici t<d
  p=new_param_bfs();
  ALLOC(p->D,G->n);
  y=P->P[n-1];
  u=P->P[j];
  i=-1;

  while((P->aux[u][0])&&(i<0)){ // tant qu'il y a encore des voisins de u non testés
    v=P->aux[u][P->aux[u][0]--]; // lit et enlève le dernier voisin dispo
    if(P->V[v]>=0) continue; // si le voisin est dans P[0] ... P[j] on le saute

    // initialise p->D: on doit le faire à chaque appel
    for(i=0;i<G->n;++i) p->D[i]=-1;
    // on enlève P[0]...P[j] du graphe pour le BFS
    for(i=0;i<=j;++i) p->D[P->P[i]]=-2;

    // calcule un chemin de v à y dans G\(P[0]-...-P[j])
    bfs(G,v,p);

    // a-t-on trouvé un chemin ?
    i=p->D[y]; // si i>=0, c'est oui
  }

  // ici i=distance de u=v_j à y
  if(i<0){ // on a pas trouvé de chemin
  fin_0:
    free_param_bfs(p);
    return 0;
  }

  // on a trouvé un chemin, on met à jour P
 fin_1:
  P->n=i+j+2; // nouvelle longueur
  // ajoute à P[0]...P[j] le chemin de P[j+1] à y en partant de y
  while(i>=0){
    P->P[i+j+1]=y;
    P->V[y]=i+j+1;
    y=p->P[y];
    i--;
  }

  /* initialise aux[u] pour tous les sommets u de P[j+1] à y non
     compris. Pour P[j] on le fait au moment de la lecture de v dans
     aux[u], et pour y on le fait une seule fois à la création
     (avec aux[y][0]=0) */

  for(i=j+1,n=P->n-1;i<n;++i){ // si j=-1, alors on fait pour x aussi
    u=P->P[i];
    P->aux[u][0]=0;
    for(v=0;v<G->d[u];v++){
      j=G->L[u][v]; // j=voisin de u
      // si pas dans P on l'ajoute comme voisin possible
      if(P->V[j]<0) P->aux[u][++P->aux[u][0]]=j;
    }
  }

  free_param_bfs(p);
  return 1;
}


void PrintPath(graph const* G, path const* P)
/*
  Affiche le chemin P d'un graphe G.
  Sert pour le débugage.
*/
{
  if((G==NULL)||(P==NULL))
    printf("NULL\n");
  else{
    int i,j,u,d;
    for(i=0;i<P->n;++i)
      if(P->V[P->P[i]]!=i) goto error;
    for(u=0;u<G->n;u++)
      if((P->V[u]>=0)&&(P->P[P->V[u]]!=u)) goto error;
    printf("P->aux:");
    if(P->aux==NULL) printf(" NULL\n");
    else{
      printf("\n");
      for(i=0;i<P->n;++i){
        u=P->P[i];
        d=P->aux[u][0];
        printf("  %d:",u);
        for(j=1;j<=d;j++){
          printf(" %d",P->aux[u][j]);
        }
        printf("\n");
      }
    }
  }
  return;

error:
  printf("Chemin incohérent.\n");
}


DeclareSlice(int);
DeclareList(int);

typedef struct {
  long * degCumuls; // cumuls des degrés, de taille G->n+1
  long * eIds; // identifiants des arêtes
  bits_t * visited; // si l'arête a été visitée
} edges_visit;

undir_eulerian_props GetUndirEulerianProps(graph const * G)
/*
  Renvoie les informations de la structure undir_eulerian_props, qui
  sont des propriétés pour la génération d'une chaine eulérienne pour G
  s'il est non orienté.
*/
{
  undir_eulerian_props props;
  props.nbOddDegs = 0;
  props.firstOdd = -1;
  ALLOC(props.degCumuls, G->n + 1);
  props.degCumuls[0] = 0;
  for (int i = 0; i < G->n; ++i) {
    int const d = G->d[i];
    props.degCumuls[i + 1] = props.degCumuls[i] + d;
    int nbLoops = 0;
    for (int a = 0; a < d; ++a) {
      if (G->L[i][a] == i) {
        ++nbLoops;
      }
    }
    if ((d - nbLoops) % 2 == 1) {
      ++props.nbOddDegs;
      if (props.firstOdd < 0) {
        props.firstOdd = i;
      }
    }
  }
  return props;
}

static void GenEdgeIds(graph * G, long degCumuls[G->n + 1], long eIds[], int neighIndex[G->n])
/*
  Trie le graphe et écrit des identifiants d'arête dans eIds. Ces
  identifiants sont dans le même ordre que les arêtes dans la liste
  d'adjacence et permettent d'avoir un identifiant unique pour l'arête
  dans un sens et dans l'autre. Les identifiants sont indexés à partir
  de 0 pour pouvoir être utilisés comme indices de tableau. Attention
  aux boucles qui ne partagent pas leur identifiant, c'est pourquoi ils
  peuvent parfois aller au-delà du G->m calculé par CountEdges(G).
*/
{
  SortGraph(G);
  long e = 0;
  for (int i = 0; i < G->n; ++i) {
    for (; neighIndex[i] < G->d[i]; ++neighIndex[i]) {
      int j = G->L[i][neighIndex[i]];
      eIds[degCumuls[i] + neighIndex[i]] = e;
      if (i < j) {
        eIds[degCumuls[j] + neighIndex[j]] = e;
        ++neighIndex[j];
      } // sinon, i == j
      ++e;
    }
  }
}

static List(int) EulerianTrailSym_rec(graph const * G, edges_visit * visit, int neighIndex[G->n], int v)
/*
  Construit récusivement un chemin eulérien à partir du sommet v sans
  repasser par la première arête allant vers parentV si le graphe est
  non orienté. Chaque appel récursif s'occupe des arêtes d'un sommet, et
  ajoute un circuit intermédiaire entre chaque ajout ; si un chemin
  plutôt qu'un cycle est retourné, il est mis à la fin (il ne devrait y
  en avoir qu'un seul au plus).
*/
{
  assert(G->sym);
  List(int) trail = NULL, trailEnd = NULL;
  list_cons(v, &trail);
  List(int) * trailPtr = &trail->next;
  while (neighIndex[v] < G->d[v]) {
    int a = neighIndex[v],
      u = G->L[v][a],
      id = visit->eIds[visit->degCumuls[v] + a];
    ++neighIndex[v];
    if (bit(visit->visited, id)) {
      continue;
    }
    bit_on(visit->visited, id);
    List(int) subTrail = EulerianTrailSym_rec(G, visit, neighIndex, u);

    List(int) * oldTrailPtr = trailPtr;
    trailPtr = &subTrail;
    while (*trailPtr != NULL) {
      u = (*trailPtr)->item;
      trailPtr = &(*trailPtr)->next;
    }
    if (u != v) {
      trailEnd = subTrail;
      trailPtr = oldTrailPtr;
    } else {
      *oldTrailPtr = subTrail;
    }
  }
  *trailPtr = trailEnd;
  return trail;
}

int * EulerianTrailSym(graph * G)
/*
  Renvoie un chemin eulérien du graphe G, ou NULL s'il n'existe pas de
  tel chemin. Le chemin part du premier sommet de degré impair, ou du
  premier sommet s'ils sont tous de degré pair. Ici, le degré exclut les
  boucles (mais pas les arêtes parallèles). Si le graphe est orienté ou
  sans sommet, on renvoie également NULL.

  On commence par vérifier s'il y a exactement zéro ou deux sommets de
  degré impair. Puis on associe des identifiants aux arêtes, pour
  pouvoir les décompter (cela trie le graphe). Enfin, on génère
  récursivement le chemin.
*/
{
  if (!G->sym || G->n == 0) {
    return NULL;
  }
  undir_eulerian_props props = GetUndirEulerianProps(G);
  if (props.nbOddDegs != 0 && props.nbOddDegs != 2) {
    free(props.degCumuls);
    return NULL;
  }

  edges_visit visit;
  visit.degCumuls = props.degCumuls;
  ALLOC(visit.eIds, props.degCumuls[G->n]);
  ALLOC0(visit.visited, bitnslots(visit.degCumuls[G->n]));
  NALLOC0(int, neighIndex, G->n);

  GenEdgeIds(G, visit.degCumuls, visit.eIds, neighIndex);
  hm_memset(neighIndex, 0, G->n);
  List(int) trailList = EulerianTrailSym_rec(G, &visit, neighIndex, max(0, props.firstOdd));

  free(visit.degCumuls);
  free(visit.eIds);
  free(visit.visited);
  free(neighIndex);

  Slice(int) trailSlice = slice_of_list(int, trailList);
  list_free(trailList);

  return trailSlice.data;
}
