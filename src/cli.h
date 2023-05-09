#ifndef GENGRAPH_CLI_H
#define GENGRAPH_CLI_H


#include "common.h"


/* constantes pour la ligne de commande */

#define PARMAX      64
/* C'est le nombre maximum de paramètres pour un graphe ayant un
   nombre de paramètres fixés (non variable). Le plus grand nombre de
   paramètres pour un tel graphe est de 62 (graphe kakutami_7x+1). */

#define DIMAX       64 /* dimension maximum pour un graphe (hypercube, pancake, ...) */
#define CMDMAX    1024 /* nb maximum de caractères sur la ligne de commande */
#define PARAMSIZE 1024 /* taille mémoire des buffers FPARAM et CPARAM (en octets) */
#define SURFACEMAX 256 /* nombre maximum de coutures d'une surface */

#define NAMEMAX    256
/* C'est le nombre maximum de caractères pour un nom de sommet y
   compris le "\0" terminal. Il faut que cela soit suffisament grand
   pour contenir un double, entier ou caractères simple, 20 caractères
   en pratique suffise. */

typedef char cmd_string[CMDMAX];

/* constantes pour le format dot et -visu */

extern double VSIZESTD, /* taille standard des sommets */
  VSIZEXY,  /* taille des sommets pour les graphes géométriques */
  LEN; /* longueur des arêtes avec dot neato */

#define URL_vis_js1  "vis.min.js"
#define URL_vis_js2  "https://cdnjs.cloudflare.com/ajax/libs/vis/4.21.0/vis.min.js"
#define URL_vis_css1 "vis.min.css"
#define URL_vis_css2 "https://cdnjs.cloudflare.com/ajax/libs/vis/4.21.0/vis.min.css"
#define GRAPH_PDF  "g.pdf"  /* nom du graphe de sortie par défaut */
#define GRAPH_HTML "g.html" /* nom du graphe de sortie html par défaut */
#define VSIZEK 5.5 /* rapport entre taille max et min des sommets (-vsize) */
#define C32 32
/* Coefficient par lequel sont multipliées les coordonnées des points
   dans le cas des graphes géométriques et le format dot. Plus la
   valeur est élevée, plus les sommets paraissent petits et les arêtes
   fines et longues */


/* codes pour les formats de sorties possibles */

enum{
  F_standard,
  F_list,
  F_matrix,
  F_smatrix,
  F_dot,
  F_userdot,
  F_html,
  F_xy,
  F_no,
};


/*
  Codes pour les algorithmes via l'option -check. La variable CHECK
  vaut l'une de ces constantes. Par défaut, CHECK=CHECK_OFF(=0). Si
  CHECK>0, alors le graphe sera stocké en mémoire. Si
  CHECK>1=CHECK_ON, alors en plus l'algorithme spécifique sera
  appliqué au graphe de sortie.
*/

enum{
  CHECK_OFF=0, // valeur par défaut
  CHECK_ON,    // graphe chargé en mémoire
  // liste des algorithmes
  CHECK_BFS,
  CHECK_DFS,
  CHECK_NCC,
  CHECK_BELLMAN,
  CHECK_STRETCH,
  CHECK_DEGENERATE,
  CHECK_PRUNE,
  CHECK_GCOLOR,
  CHECK_DEG,
  CHECK_ISO,
  CHECK_SUB,
  CHECK_ISUB,
  CHECK_MINOR,
  CHECK_TWDEG,
  CHECK_TW,
  CHECK_PS1,
  CHECK_PS1b,
  CHECK_PS1c,
  CHECK_PS1x,
  CHECK_GIRTH,
  CHECK_RADIUS,
  CHECK_BALL,
  CHECK_DIAMETER,
  CHECK_VOLM,
  CHECK_PATHS,
  CHECK_MAINCC,
  CHECK_SUBDIV,
  CHECK_KCOLOR,
  CHECK_KCOLORSAT,
  CHECK_KINDEPSAT,
  CHECK_INFO,
  CHECK_SIMPLIFY,
  CHECK_RS_CLUSTER,
  CHECK_RS_DCR,
  CHECK_RS_AGMNT,
  CHECK_RS_TZRPLG,
  CHECK_RS_BC,
  CHECK_RS_HDLBR,
};


/*
  Codes pour la variable XYtype indiquant le type de
  distribution/génération des points (xpos,ypos) des graphes
  géométriques.
*/

enum{
  XY_FILE,    // points lus à partir d'un fichier
  XY_UNIF,    // points selon une loi uniforme
  XY_PLAW,    // points selon une loi en puissance
  XY_PERM,    // points selon une permutation 𝜋, (i,𝜋(i))
  XY_MESH,    // points sur une grille Xmesh x Ymesh
  XY_CIRCLE,  // points aléatoires sur un cercle de rayon 1
  XY_CYCLE,   // points réguliers sur un cercle de rayon 1
  XY_RPOLY,   // points aléatoire dans un polygone convexe régulier
  XY_DISK,    // points dans le disque unité triés selon l'angle
  XY_HYPER,   // points selon une loi en puissance dans le disque unité
  XY_CONVEX,  // points dans le disque en position convexe
  XY_CONVEX2, // variante de XY_CONVEX
  XY_USER,    // points définis par la fonction d'adjacence
};


void name_vector(string const S,
                 const int* const R, int const n,
                 cstring sep, cstring par, int const d,
                 cstring f);

void name_base(string const S,
               int u, int const b, int n,
               cstring sep, cstring par, int const d);


string MakeCMD(string s, int const deb, int const fin);

cstring GetArgInc(int *i);
void NextArg(int *i);
void CheckHelp(int *i);
void Help(int i);
void ListGraphs(void);
void Version(void);
void PipeDot(int j);
void Visu(int j);
void Visuh(int j);
void MainCC(int j);


extern int ARGC;        /* variable globale pour argc */
extern cstring *ARGV;     /* variable globale pour argv */


#endif
