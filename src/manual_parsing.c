#include "manual_parsing.h"

#include <ctype.h>


cstring heading_prefixes[] = { NULL, "", "   ", "....  ", "....     ", "....        " };
int heading_prefixes_len[] = { 0, 0, 3, 6, 9, 12 }, heading_levels_nb = ARRAY_SIZE(heading_prefixes) - 1;

InitReplacementData(remove_delimiters, (
    { "....", "" },
    { "``", "" }, { "''", "" }, { "^^", "" }, { ",,", "" },
    { "*'*", "" }, { "/'/", "" }, { "+'+", "" }, { "_'_", "" }, { "~'~", "" },
    { "/!\\", "" }, { "(!)", "" },
    { "[[[", "", .no_escape = true }, { "]]]", "", .no_escape = true },
    { "[[", "", .no_escape = true }, { "]]", "", .no_escape = true }, { "[", "[" }, { "]", "]" },
  ), "\\");


bool has_prefix(cstring str, cstring prefix)
{
  while (*str != '\0' && *prefix != '\0' && *str == *prefix) ++str, ++prefix;
  return *prefix == '\0';
}

extern inline bool none_of(char crt, cstring searched_for);

bool _matches_one_of(cstring str, int nb_fields, cstring patterns[], ...)
{
  ++nb_fields; // Pour le champ rajouté par la macro, dans lequel on capture une espace en fin
  for (int patNum = 0; patterns[patNum] != NULL; ++patNum) {
    va_list ap;
    va_start(ap, patterns);
    char pat[strlen(patterns[patNum]) + 6];
    sprintf(pat, "%s%s", patterns[patNum], "%1[ ]");
    int ret = vsscanf(str, pat, ap);
    va_end(ap);
    if (ret == nb_fields) {
      return true;
    }
  }
  return false;
}


int get_heading_level(cstring line)
{
  for (int level = 1; level < ARRAY_SIZE(heading_prefixes); ++level) {
    if (strncmp(line, heading_prefixes[level], heading_prefixes_len[level]) == 0 &&
        none_of(line[heading_prefixes_len[level]], " .")) {
      return level;
    }
  }
  return 0;
}

extern inline bool is_example_start(int indent, cstring line, int * pos);
extern inline bool is_pre_start(int indent, cstring line, int * pos);
extern inline bool is_ul_start(int indent, cstring line);


int replace(ReplacementState * state, ReplacementData const * data)
{
  cstring src = state->src;
  string dest = state->dest;
  while (*src != '\0') {
    if (data->escape_str != NULL && has_prefix(src, data->escape_str)) {
      // La chaine d'échappement permet d'échapper n'importe quelle unité (qui a no_escape à false),
      // ainsi qu'elle-même bien qu'elle n'ait pas forcément besoin d'être échappée.
      int escape_len = strlen(data->escape_str);
      src += escape_len;
      int str_num = 0;
      while (str_num < data->nb_units && (data->units[str_num].no_escape || !has_prefix(src, data->units[str_num].src))) {
        ++str_num;
      }
      if (str_num < data->nb_units) {
        ReplUnit * unit = &data->units[str_num];
        src += strlen(unit->src);
        dest += sprintf(dest, "%s", unit->src);
      } else {
        if (has_prefix(src, data->escape_str)) {
          src += escape_len;
        }
        dest += sprintf(dest, "%s", data->escape_str);
      }
    } else {
      int str_num = 0;
      while (str_num < data->nb_units && !has_prefix(src, data->units[str_num].src)) {
        ++str_num;
      }
      if (str_num < data->nb_units) {
        *dest = '\0';
        if (data->plain_text_processor != NULL) {
          dest = state->dest + sprintf(state->dest, "%s", data->plain_text_processor(state->dest).s);
        }
        ReplUnit * unit = &data->units[str_num];
        int src_len = strlen(unit->src);
        while (unit->dest == NULL) {
          --unit;
          --str_num;
        }
        src += src_len;
        cstring replacement = unit->dest;
        if (unit->closing_dest != NULL) {
          if (unit->opening_start_in_src == NULL) {
            // Si aucune fonction de transformation n'est fournie, ces pointeurs servent comme booléen
            unit->opening_start_in_src = src;
            unit->opening_start_in_dest = dest;
            if (unit->callback != NULL) {
              replacement = "";
            }
          } else {
            if (unit->callback != NULL) {
              // Si une fonction de transformation est fournie, le délimiteur d'ouverture n'a pas été ajouté dans dest.
              // Ici, on a atteint le délimiteur de fermeture dans src.
              // On commence par sauvegarder le contenu entre les délimiteurs.
              size_t src_content_len = src - src_len - unit->opening_start_in_src,
                dest_content_len = dest - unit->opening_start_in_dest;
              char src_content[src_content_len + 1], dest_content[dest_content_len + 1];
              memcpy(src_content, unit->opening_start_in_src, src_content_len * sizeof(*src_content));
              memcpy(dest_content, unit->opening_start_in_dest, dest_content_len * sizeof(*dest_content));
              src_content[src_content_len] = '\0';
              dest_content[dest_content_len] = '\0';
              dest = unit->opening_start_in_dest;
              // Le contenu source est donné à la fonction de transformation.
              // La valeur de retour est donnée en paramètre au délimiteur d'ouverture.
              // Puis le contenu destination est réécrit (déplacé). Le délimiteur de fin est écrit juste après.
              dest += sprintf(dest, unit->dest, unit->callback(src_content).s);
              dest += sprintf(dest, "%s", dest_content);
            }
            unit->opening_start_in_src = NULL;
            unit->opening_start_in_dest = NULL;
            replacement = unit->closing_dest;
          }
        }
        dest += sprintf(dest, "%s", replacement);
        *state = (ReplacementState){ .src = src, .dest = dest };
        return str_num;
      } else {
        *dest = *src;
        ++src;
        ++dest;
      }
    }
  }
  *dest = '\0';
  if (data->plain_text_processor != NULL) {
    dest = state->dest + sprintf(state->dest, "%s", data->plain_text_processor(state->dest).s);
  }
  for (int str_num = 0; str_num < data->nb_units; ++str_num) {
    ReplUnit * unit = &data->units[str_num];
    if (unit->callback != NULL) {
      unit->opening_start_in_src = NULL;  // Évite un plantage au cas où le contenu est réparti sur plusieurs lignes
      unit->opening_start_in_dest = NULL; // TODO : la lecture devrait être faite paragraphe par paragraphe et non ligne par ligne
    }
  }
  *state = (ReplacementState){ .src = src, .dest = dest };
  return -1;
}

parser_buf replace_all(cstring text, ReplacementData const * data)
{
  parser_buf buf;
  ReplacementState state = { text, buf.s };
  while (replace(&state, data) >= 0) {}
  return buf;
}


parser_buf canonicalize_option(cstring text, bool remove_vals)
{
  parser_buf buf = replace_all(text, &remove_delimiters);
  int pos_out = 0, depth = 0, last_open_pos;
  bool in_alternative = false;
  cstring const opening_par = remove_vals ? "[(<" : "[(", closing_par = remove_vals ? ">)]" : ")]";
  // On supprime toutes les parties entre [] () <> ou après |.
  // On écrit en place dans buf.s.
  for (int pos_in = 0; buf.s[pos_in] != '\0'; ++pos_in) {
    if (isspace(buf.s[pos_in])) {
      in_alternative = false;
      while (isspace(buf.s[pos_in + 1])) {
        ++pos_in;
      }
      buf.s[pos_in] = ' '; // On remplace les suites d'espacements par une seule espace
      // On s'arrête si on a un « n » ou « n_i », que l'on considère comme des paramètres
      // à ne pas mettre dans l'identifiant, sauf si le texte commence par « - »
      if (depth <= 0 && buf.s[0] != '-' && islower(buf.s[pos_in + 1]) &&
          (strchr(" _\n", buf.s[pos_in + 2]) != NULL || buf.s[pos_in + 2] == '\0')) {
        break;
      }
    } else if (strchr(opening_par, buf.s[pos_in]) != NULL) {
      ++depth;
      last_open_pos = pos_in;
      if (pos_in > 0 && isspace(buf.s[pos_out - 1])) {
        --pos_out;
      }
    } else if (buf.s[pos_in] == '|') {
      if (depth <= 0) {
        in_alternative = true;
      } else if (depth == 1 && last_open_pos >= 0 && buf.s[last_open_pos] == '[') {
        // Dans « [a|b] », on prend « a »
        if (last_open_pos > 0 && isspace(buf.s[last_open_pos - 1])) {
          ++pos_out;
        }
        int len = pos_in - last_open_pos - 1;
        char buf2[len + 1];
        sprintf(buf2, "%.*s", len, buf.s + last_open_pos + 1);
        strcpy(buf.s + pos_out, buf2);
        pos_out += len;
        last_open_pos = -1;
      }
    } else if (!in_alternative && has_prefix(buf.s + pos_in, "...")) {
      break; // On s'arrête si on a un « ... » extérieur
    }
    if (depth <= 0 && !in_alternative) {
      buf.s[pos_out] = buf.s[pos_in];
      ++pos_out;
    }
    if (strchr(closing_par, buf.s[pos_in]) != NULL) {
      --depth;
      last_open_pos = -1;
    }
  }
  buf.s[pos_out] = '\0';
  return buf;
}

parser_buf gen_id(cstring text)
{
  parser_buf buf = canonicalize_option(text, true);
  InitReplacementData(id_repl_data, ({ " ", "_" }, { " ", "_" }));
  return replace_all(buf.s, &id_repl_data);
}


void trim_linefeed(string line)
{
  int len = strlen(line);
  if (len > 0 && line[len - 1] == '\n') {
    line[len - 1] = '\0';
  }
}


void print_indented(FILE * input_file, int indent, int indent_to_remove, text_processor processor)
{
  parser_buf line;
  long before_line = ftell(input_file);
  while (fgets(line.s, BUF_LEN, input_file) != NULL && strspn(line.s, " ") >= indent) {
    printf("%s", processor != NULL ? processor(line.s + indent_to_remove).s : line.s + indent_to_remove);
    before_line = ftell(input_file);
  }
  fseek(input_file, before_line, SEEK_SET);
}
