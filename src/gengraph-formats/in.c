#include "internal.h"
#include <gengraph/selectors.h>


gdesc_t * File2List(FILE * f, bool (* idFilter)(void * arg, int id), void * arg)
/*
  Lit le fichier "f" contenant un graphe ou un groupe de graphes
  au format standard, et retourne le contenu dans une liste.

  Exemple pour le fichier :
    [0] 0-1 2 1-2-3 5->4
    [1] 0-(2 3) 4 5->(6 7)
    [5] 0-1
    [8] 0->2-1
  La liste retournée sera : {
    (T_NB, 4),
    (T_ID, 0), (T_NODE, 0), (T_EDGE, 1), (T_NODE, 2), (T_NODE, 1),
      (T_EDGE, 2), (T_EDGE, 3), (T_NODE, 5), (T_ARC, 4),
    (T_ID, 1), (T_NODE, 0), (T_OPENE, 2), (T_EDGE, 3), (T_NODE, 4),
      (T_NODE, 5), (T_OPENA, 6), (T_ARC, 7)
    (T_ID, 5), (T_NODE, 0), (T_EDGE, 1),
    (T_ID, 8), (T_NODE, 0), (T_ARC, 2), (T_EDGE, 1)
  }
*/
{
  gdesc_t * GL = NULL, * * GL_next = &GL; // tête de la liste, et prochain élément

  int n = 0; // nb de graphes dans le groupe
  int t = -2; // t=T_EDGE/T_ARC si dans une étoile -(), t=-1 si on peut en ouvrir, t=-2 sinon
  bool skip = false; // on saute les graphes d'id pas dans idSel

  // même si fscanf() échoue, elle risque de faire avancer la lecture, donc on utilise fseek() constamment
  #define fscanf_from(f, p, ...) (fseek(f, p, SEEK_SET), fscanf(f, __VA_ARGS__))
  /*
    %u ne suffit malheureusement pas à empêcher les valeurs négatives ni « -0 ». On utilise cette macro
    pour scanner les entiers naturels de façon sure, en commençant par vérifier qu'il y a bien un chiffre.
    Remarque : devant %d, les espaces sont déjà sautées. On autorise les espaces partout.
  */
  #define fscanf_natint(f, p, prefix, suffix, s, v) \
    (fscanf_from(f, p, prefix " %1[0-9]", s) == 1 ? fscanf_from(f, p, prefix "%d " suffix, v) : 0)
  fscanf(f, " ");
  while (!feof(f)) {
    long p = ftell(f);
    char s[2]; // sentinelle pour fscanf()
    int v; // valeur lue
    bool error = false;

    if (fscanf(f, "//%*[^\n] "), ftell(f) >= p + 2) { // on a lu au moins 2 caractères -> commentaire

    } else if (fscanf_natint(f, p, "[", "]", s, &v) == 1) {
      skip = idFilter != NULL && !idFilter(arg, v);
      if (!skip) { GL_next = GDesc_Insert(GL_next, v, T_ID); ++n; }
    } else if (skip) {
      fscanf_from(f, p, " %*c"); // saute au moins un caractère

    } else if (fscanf_natint(f, p, , , s, &v) == 1) {
      if (t >= 0 && fscanf(f, " %1[)]", s) == 1) {
        GL_next = GDesc_Insert(GL_next, v, t); t = -2;
      } else {
        GL_next = GDesc_Insert(GL_next, v, t < 0 ? T_NODE : t);
        if (t < -1) t = -1;
      }
    } else if (t < 0 && fscanf_natint(f, p, "* -> ", , s, &v) == 1) {
      GL_next = GDesc_Insert(GL_next, v, T_UNIN); t = -1;
    } else if (t == -1) {
      if (fscanf_natint(f, p, "- ", , s, &v) == 1) {
        GL_next = GDesc_Insert(GL_next, v, T_EDGE);
      } else if (fscanf_natint(f, p, "-> ", , s, &v) == 1) {
        GL_next = GDesc_Insert(GL_next, v, T_ARC);
      } else if (fscanf_natint(f, p, "- ( ", , s, &v) == 1) {
        GL_next = GDesc_Insert(GL_next, v, T_OPENE);
        p = ftell(f);
        if (fscanf(f, " %1[)]", s) == 1) t = -2;
        else { t = T_EDGE; fseek(f, p, SEEK_SET); }
      } else if (fscanf_natint(f, p, "-> ( ", , s, &v) == 1) {
        GL_next = GDesc_Insert(GL_next, v, T_OPENA);
        p = ftell(f);
        if (fscanf(f, " %1[)]", s) == 1) t = -2;
        else { t = T_ARC; fseek(f, p, SEEK_SET); }
      } else if (fscanf_from(f, p, "- %1[*]", s) == 1) {
        GL_next = GDesc_Insert(GL_next, -1, T_UNIV);
        t = -2;
      } else if (fscanf_from(f, p, "-> %1[*]", s) == 1) {
        GL_next = GDesc_Insert(GL_next, -1, T_UNOUT);
        t = -2;
      } else {
        error = true;
      }
    } else {
      error = true;
    }

    if (error) {
      // rien d'adéquat
      char word[17] = "";
      fscanf_from(f, p, "%16[!-~]", word); // ! à ~ : caractères 33 à 126, ASCII imprimables
      if (word[0] == '\0') FatalError(GGERR_NON_ASCII_PRINTABLE_DATA, p, fgetc(f));
      else FatalError(GGERR_WRONG_INPUT_FORMAT_AT, p, word);
    }

    fscanf(f, " ");
  }
  #undef fscanf_from
  #undef next_is_figure

  if (t >= 0) FatalError(GGERR_WRONG_INPUT_AT_END);

  if (n > 0) { // on a un groupe
    // on ajoute en tête de la liste un nouvel élément indiquant le nombre de graphes du groupe
    GDesc_Insert(&GL, n, T_NB);
  }

  return GL; // on retourne la tête
}


graph_or_group_t Path2Group(cstring path, int flags)
/*
  Renvoie un graphe ou un groupe à partir d'un chemin :
  soit <fichier> soit <fichier>:<sélecteur>.
*/
{
  intsel_t * idSel = NULL;

  FILE * f = strcmp(path, "-") == 0 ? stdin : fopen(path, "rb");
  if (f == NULL) {
    cstring r = strrchr(path, ':'); // est-ce <fichier>:<sélecteur> ?
    if (r == NULL) FatalError(GGERR_CANNOT_ACCESS_FILE, path);
    char path2[r - path + 1];
    sprintf(path2, "%.*s", (int)(r - path), path);
    f = strcmp(path2, "-") == 0 ? stdin : fopen(path2, "rb");
    if (f == NULL) FatalError(GGERR_CANNOT_ACCESS_FILE, path2);
    idSel = new_intsel(r + 1);
  }

  if (fseek(f, 0, SEEK_CUR) != 0) {
    // fseek() ne fonctionne pas (cas des tubes, notamment l'entrée des terminaux), on utilise un fichier temporaire
    FILE * f2 = tmpfile();
    int c;
    while ((c = fgetc(f)) != EOF) fputc(c, f2);
    rewind(f2);
    if (f != stdin) fclose(f);
    f = f2;
  }

  void const * idFilter = idSel == NULL ? NULL : IntSelMatch;
  graph_or_group_t GG = List2Group(File2List(f, idFilter, idSel), flags);
  fclose(f);
  free_intsel(idSel);
  return GG;
}

graph_or_group_t String2Group(cstring str, int flags)
/*
  Renvoie un graphe ou un groupe à partir d'une description au format standard
  donnée directement en paramètre.
*/
{
  FILE *f = tmpfile();
  fputs(str, f);
  rewind(f);

  graph_or_group_t GG = List2Group(File2List(f, NULL, NULL), flags);
  fclose(f);
  return GG;
}
