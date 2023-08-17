#include "manual_parsing.h"

#include <stdarg.h>


cstring heading_prefixes[] = { NULL, "", "   ", "....  ", "....     ", "....        " };
int heading_prefixes_len[] = { 0, 0, 3, 6, 9, 12 }, heading_levels_nb = ARRAY_SIZE(heading_prefixes) - 1;

InitReplacementData(remove_delimiters, (
    { "``", "" }, { "''", "" }, { "^^", "" }, { ",,", "" },
    { "*'*", "" }, { "/'/", "" }, { "+'+", "" }, { "_'_", "" }, { "~'~", "" },
    { "/!\\", "" }, { "(!)", "" },
    { "[[[", "" }, { "]]]", "" }, { "[[", "" }, { "]]", "" },
    { "• ", "• " }, { "#. ", "#. " },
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

string get_hint_suffix(string line)
{
  int line_len = strlen(line), suffix_pos = line_len - STRING_LEN(" ....") - (line_len > 0 && line[line_len - 1] == '\n' ? 1 : 0);
  return line + (suffix_pos > 0 && has_prefix(line + suffix_pos, " ....") ? suffix_pos : line_len);
}

bool is_example_start(int indent, cstring line, int * pos)
{
  return indent >= 6 &&
    matches_one_of(line + indent, 0,
      ("Ex:%n", "Ex%*1[ ]:%n", "Ex :%n", "Ex%*[0-9]:%n", "Ex%*[0-9]%*1[ ]:%n", "Ex%*[0-9] :%n"), pos);
}

extern inline bool is_pre_start(int indent, cstring line, int * pos);
extern inline bool is_ul_start(int indent, cstring line);
extern inline bool is_ol_start(int indent, cstring line);


ReplUnit * replace(ReplacementState * state, ReplacementData const * data)
{
  cstring src = state->src;
  string dest = state->dest;
  while (*src != '\0') {
    if (data->escape_str != NULL && has_prefix(src, data->escape_str)) {
      // La chaine d'échappement permet d'échapper le premier caractère de n'importe quelle unité,
      // ainsi que son premier caractère bien qu'elle n'ait pas forcément besoin d'être échappée.
      int escape_len = strlen(data->escape_str);
      src += escape_len;
      int str_num = 0;
      while (str_num < data->nb_units && !has_prefix(src, data->units[str_num].src)) {
        ++str_num;
      }
      if (str_num >= data->nb_units && !has_prefix(src, data->escape_str)) {
        src -= escape_len;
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
          if (!unit->is_open) {
            unit->opening_start_in_src = src;
            unit->opening_start_in_dest = dest;
            unit->is_open = true;
            if (unit->callback != NULL) {
              replacement = "";
            }
          } else {
            if (unit->callback != NULL) {
              // Si une fonction de transformation est fournie, le délimiteur d'ouverture n'a pas été ajouté dans dest.
              // Ici, on a atteint le délimiteur de fermeture dans src.
              // On commence par sauvegarder le contenu qui se trouve entre les délimiteurs.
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
              // Puis le contenu destination est réécrit (déplacé). Le délimiteur de fin sera écrit juste après.
              dest += sprintf(dest, unit->dest, unit->callback(src_content).s);
              dest += sprintf(dest, "%s", dest_content);
            }
            unit->is_open = false;
            replacement = unit->closing_dest;
          }
        }
        dest += sprintf(dest, "%s", replacement);
        *state = (ReplacementState){ .src = src, .dest = dest };
        return unit;
      }
    }
    *dest = *src;
    ++src;
    ++dest;
  }
  *dest = '\0';
  if (data->plain_text_processor != NULL) {
    dest = state->dest + sprintf(state->dest, "%s", data->plain_text_processor(state->dest).s);
  }
  for (int str_num = 0; str_num < data->nb_units; ++str_num) {
    data->units[str_num].is_open = false; // Nettoie en cas de délimiteur non fermé
  }
  *state = (ReplacementState){ .src = src, .dest = dest };
  return NULL;
}

parser_buf replace_all(cstring text, ReplacementData const * data)
{
  parser_buf buf;
  ReplacementState state = { text, buf.s };
  while (replace(&state, data) != NULL) {}
  return buf;
}


bool get_option_case(OptionCasesState * state)
{
  if (state->next_pos_stack[0].depth < 0) {
    return false;
  } else if (state->stack_len > 0) {
    --state->stack_len;
  }
  cstring in_text = state->in_text;
  string out_text = state->out_text;
  OptionCasesStatePos * initial_pos = &state->next_pos_stack[state->stack_len];
  int initial_depth = initial_pos->depth, depth = initial_depth, taken_depth = depth,
    pos_out = initial_pos->out;
  if (pos_out > 0 && out_text[pos_out - 1] == '\0') {
    out_text[pos_out - 1] = ' ';
  }
  cstring const * brackets = state->canonical ? (cstring const[]){ "[(<", ">)]" } : (cstring const[]){ "[(", ")]" };
  for (int pos_in = initial_pos->in; in_text[pos_in] != '\0'; ++pos_in) {
    char in_crt = in_text[pos_in];
    if (isspace(in_crt)) {
      if (taken_depth < 0) {
        taken_depth = 0;
      }
      while (isspace(in_text[pos_in + 1])) {
        ++pos_in;
      }
      if (depth == 0) {
        if (islower(in_text[pos_in + 1]) && (strchr(" _\n", in_text[pos_in + 2]) != NULL || in_text[pos_in + 2] == '\0')) {
          if (state->canonical) {
            break; // Stoppe sur lettre seule ou lettre avec indice
          } else {
            ++pos_in;
            cstring word_end = strchr(in_text + pos_in, ' ');
            if (word_end == NULL) {
              word_end = in_text + pos_in + strlen(in_text + pos_in);
            }
            int word_len = word_end - (in_text + pos_in);
            pos_out += sprintf(out_text + pos_out, " <%.*s>", word_len, in_text + pos_in);
            pos_in += word_len - 1;
            continue;
          }
        }
        state->next_pos_stack[state->stack_len].out = pos_out + 1;
      }
      if (depth <= taken_depth) {
        out_text[pos_out] = ' ';
        ++pos_out;
      }
    // Ce qui suit est un fouillis qui ne gère même pas bien tous les cas
    } else if (strchr(brackets[0], in_crt) != NULL) {
      if (taken_depth == depth) {
        if (in_crt == '[') {
          OptionCasesStatePos * next_pos = &state->next_pos_stack[state->stack_len];
          next_pos[1] = *next_pos;
          next_pos->in = pos_in + 1; // Prépare pour [a], mais continue comme si [a|b]
          next_pos->out = pos_out;
          next_pos->depth = depth + 1;
          ++state->stack_len;
          ++taken_depth;
        } else if (pos_out > 0 && out_text[pos_out - 1] == ' ') {
          --pos_out;
        }
      }
      ++depth;
    } else if (depth > 0 && strchr(brackets[1], in_crt) != NULL) {
      if (!state->canonical && (has_prefix(in_text + pos_in + 1, "...") || has_prefix(in_text + pos_in + 1, "…"))) {
        return state->stack_len > 0 && get_option_case(state);
      }
      --depth;
      if (taken_depth > depth) { // Cas [a] (par opposition à [a|b])
        if (taken_depth > initial_depth) {
          while (state->next_pos_stack[state->stack_len - 1].depth > taken_depth) {
            --state->stack_len;
          }
          OptionCasesStatePos * next_pos = &state->next_pos_stack[state->stack_len - 1];
          bool space_before = out_text[next_pos->out - 1] == ' ';
          pos_out = next_pos->out - (next_pos->out > 0 && space_before ? 1 : 0);
          next_pos->depth = depth + 1;
          if (state->canonical && space_before) {
            --state->stack_len;
          }
        } else {
          --initial_depth;
        }
        taken_depth = depth;
      }
    } else if (depth <= taken_depth) {
      if (in_crt == '|') {
        if (depth > 0 && depth > initial_depth) {
          --state->stack_len;
        }
        OptionCasesStatePos * next_pos = &state->next_pos_stack[state->stack_len];
        next_pos->in = pos_in + 1;
        next_pos->depth = depth;
        if (state->stack_len > 0 && next_pos[-1].out > next_pos->out) {
          // Essaie de limiter les mauvais résultats avec les imbrications du style [a|b-[c|d]|e]
          OptionCasesStatePos next_pos2 = next_pos[-1];
          next_pos[-1] = *next_pos;
          *next_pos = next_pos2;
        }
        ++state->stack_len;
        --taken_depth;
      } else if (has_prefix(in_text + pos_in, "...") || has_prefix(in_text + pos_in, "…")) {
        if (pos_out > 0 && out_text[pos_out - 1] == ' ') {
          --pos_out;
        }
        break;
      } else {
        out_text[pos_out] = in_crt;
        ++pos_out;
      }
    }
  }
  out_text[pos_out] = '\0';
  if (state->stack_len == 0) {
    initial_pos->depth = -1;
  }
  if (state->spaces2us) {
    InitReplacementData(id_repl_data, ({ " ", "_" }, { " ", "_" }));
    parser_buf out_buf = replace_all(out_text, &id_repl_data);
    strcpy(out_text, out_buf.s);
  }
  return true;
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

void get_indented(FILE * input_file, string buf, int indent)
{
  trim_linefeed(buf);
  if (indent <= 0) {
    return;
  }
  parser_buf line;
  long before_line = ftell(input_file);
  int pos = strlen(buf), line_indent, useless;
  while (fgets(line.s, BUF_LEN, input_file) != NULL && (line_indent = strspn(line.s, " ")) >= indent &&
      !is_pre_start(line_indent, line.s, &useless) && !is_example_start(line_indent, line.s, &useless) &&
      !is_ul_start(indent, line.s) && !is_ol_start(indent, line.s)) {
    trim_linefeed(line.s);
    pos += sprintf(buf + pos, " %s", line.s + line_indent);
    before_line = ftell(input_file);
  }
  fseek(input_file, before_line, SEEK_SET);
}
