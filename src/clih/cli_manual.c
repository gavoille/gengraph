#include "parsing.h"
#include "clih.h"


/*
  Pour le formatage
  -----------------
  En C, \e n'est pas standard, il faut utiliser \33.

  Effacer :
    \ec   -> réinitialiser (effacer) complètement la console (comme clear)
    \e[2J -> écrire un écran de lignes vides
    \e[K  -> effacer la fin de la ligne

  Déplacer le curseur :
    \e[H        -> tout en haut à gauche
    \e[<n><dir> -> de n cases dans la direction dir
    Directions : A -> haut ; B -> bas ; C -> droite ; D -> gauche

  Mise en forme :
    \e[<1>;<2>;...;<n>m
    Possibilités : soit <mode> entre 0 et 9 ; soit <cible><couleur> avec couleur entre 0 et 7
    Cibles : 3 ou 9 -> texte ; 4 ou 10 -> fond
    Commandes Bash pour tout voir :
      for i in `seq 0 9`; do
        echo -ne '\\e['$i'm -> \e['$i'mHello, World!\e[0m\t\t'
        echo -ne '\\e[33;40;'$i'm -> \e[33;40;'$i'mHello, World!\e[0m\n'
      done
      for i in `seq 0 7`; do
        echo -ne '\\e[3'$i'm -> \e[3'$i'mHello, World!\e[0m\t\t'
        echo -ne '\\e[4'$i'm -> \e[4'$i'mHello, World!\e[0m\n'
      done
      for i in `seq 0 7`; do
        echo -ne '\\e[9'$i'm -> \e[9'$i'mHello, World!\e[0m\t\t'
        echo -ne '\\e[10'$i'm -> \e[10'$i'mHello, World!\e[0m\n'
      done

  Tableaux :
    ┌┬┬─┐
    ├┼┤ │
    └┴┴─┘
*/


static text_processor format_query;


struct winsize win_size = { .ws_row = 40, .ws_col = 120 };

static InitReplacementData(delimiters, (
    // "" en troisième cause l’ajout dans la pile dans cli_preprocessor()
    { "``", "\33[95m", "" }, { "''", "", "" }, { "^^", "^(", ")" }, { ",,", "_(", ")" },
    { "*'*", "\33[1m", "" }, { "/'/", "\33[3m", "" }, { "+'+", "\33[92m", "" },
    { "_'_", "\33[4m", "" }, { "~'~", "\33[9m", "" },
    { "/!\\", "\33[93m", "" }, { "(!)", "\33[31m", "" },
    { "[[[", "\33[94m", "" }, { "]]]" }, { "[[", "" }, { "]]", "" },
    { "• ", "• " }, { "#. ", "#. " },
  ), "\\");
static char delims_stack[12][8];
static int delims_stack_len = 0;


static inline void delims_stack_push(cstring formatting_code)
{
  assert(delims_stack_len < ARRAY_SIZE(delims_stack));
  sprintf(delims_stack[delims_stack_len], "%.*s", (int)(ARRAY_SIZE(*delims_stack) - 1), formatting_code);
  ++delims_stack_len;
}

static inline void delims_stack_pop()
{
  assert(delims_stack_len > 0);
  --delims_stack_len;
}

static inline void assign_delims_stack(char dest[][8], int * dest_len, char const src[][8], int src_len)
{
  *dest_len = src_len;
  memcpy(dest, src, src_len * sizeof(*src));
}

static int sprint_delims_stack(string buf)
{
  int pos = sprintf(buf, "\33[0");
  for (int delim_num = 0; delim_num < delims_stack_len; ++delim_num) {
    pos += sprintf(buf + pos, ";%s", delims_stack[delim_num]);
  }
  pos += sprintf(buf + pos, "m");
  return pos;
}

static parser_buf format_query(cstring text)
{
  parser_buf buf;
  cstring word_end = strchr(text, ' ');
  if (word_end == NULL) {
    int pos = sprintf(buf.s, "\33[33m%s", text);
    sprint_delims_stack(buf.s + pos);
  } else {
    int pos = sprintf(buf.s, "\33[33m%.*s", (int)(word_end - text), text);
    pos += sprint_delims_stack(buf.s + pos);
    cstring params_end = strstr(word_end, " (= ");
    if (params_end == NULL) {
      strcpy(buf.s + pos, word_end);
    } else {
      pos += sprintf(buf.s + pos, "%.*s\33[2;3m (= \33[33m", (int)(params_end - word_end), word_end);
      cstring equiv = params_end + STRING_LEN(" (= ");
      word_end = strpbrk(equiv, " )");
      if (word_end == NULL) {
        strcpy(buf.s + pos, equiv);
      } else {
        delims_stack_push("2");
        delims_stack_push("3");
        pos += sprintf(buf.s + pos, "%.*s", (int)(word_end - equiv), equiv);
        pos += sprint_delims_stack(buf.s + pos);
        pos += sprintf(buf.s + pos, "%s", word_end);
        delims_stack_pop();
        delims_stack_pop();
      }
      sprint_delims_stack(buf.s + pos);
    }
  }
  return buf;
}

static parser_buf cli_preprocessor(cstring text)
{
  parser_buf buf;
  ReplacementState replState = { text, buf.s };
  ReplUnit * unit;
  while ((unit = replace(&replState, &delimiters)) != NULL) {
    if (unit->closing_dest != NULL && unit->closing_dest[0] == '\0') {
      if (streq(unit->src, "''")) {
        if (!unit->is_open) {
          string query = unit->opening_start_in_dest;
          replState.dest = query + sprintf(query, "%s", format_query(query).s);
        }
      } else if (unit->is_open) {
        char delim[ARRAY_SIZE(*delims_stack)];
        sprintf(delim, "%.*s", (int)(strlen(unit->dest) - 3), unit->dest + 2);
        delims_stack_push(delim);
      } else {
        delims_stack_pop();
        replState.dest += sprint_delims_stack(replState.dest);
      }
    }
  }
  return buf;
}

parser_buf cli_preprocess_with_delims(cstring text)
{
  parser_buf buf_in = cli_preprocessor(text), buf_out;
  int pos = sprint_delims_stack(buf_out.s), len = strlen(buf_in.s);
  if (len > 0 && buf_in.s[len - 1] == '\n') {
    --len;
  }
  sprintf(buf_out.s + pos, "%.*s\33[0m\n", len, buf_in.s);
  return buf_out;
}

parser_buf cli_preprocess_with_wrap(cstring text)
{
  int indent = strspn(text, " ");
  #define assign_delims_stack(dest, src) \
    assign_delims_stack(dest##delims_stack, &dest##delims_stack_len, src##delims_stack, src##delims_stack_len);
  char my_delims_stack[ARRAY_SIZE(delims_stack)][ARRAY_SIZE(*delims_stack)];
  int my_delims_stack_len = delims_stack_len;
  assign_delims_stack(my_, );
  parser_buf buf_in;
  int pos_in = sprint_delims_stack(buf_in.s);
  if (is_ul_start(indent, text)) { // On prépare buf_in d'abord
    pos_in += sprintf(buf_in.s + pos_in, "%*s\33[33m• ", indent, "");
    pos_in += sprint_delims_stack(buf_in.s + pos_in);
    strcpy(buf_in.s + pos_in, cli_preprocessor(text + indent + STRING_LEN("• ")).s);
    indent += 2;
  } else {
    strcpy(buf_in.s + pos_in, cli_preprocessor(text).s);
  }
  char old_delims_stack[ARRAY_SIZE(delims_stack)][ARRAY_SIZE(*delims_stack)];
  int old_delims_stack_len = delims_stack_len; // C'est vraiment trop complexe…
  assign_delims_stack(old_, );
  assign_delims_stack(, my_);
  parser_buf buf_out;
  int pos_out = 0, cur_col = 0, last_space_pos_out = -1, last_space_col = -1;
  bool in_code = false;
  for (pos_in = 0; buf_in.s[pos_in] != '\0'; ++pos_in) {
    if (cur_col + 1 >= win_size.ws_col && last_space_col > indent) {
      char next_line_beg[pos_out - last_space_pos_out];
      sprintf(next_line_beg, "%.*s", pos_out - (last_space_pos_out + 1), buf_out.s + last_space_pos_out + 1);
      pos_out = last_space_pos_out + sprintf(buf_out.s + last_space_pos_out, "\33[0m\n");
      assign_delims_stack(, my_);
      pos_out += sprint_delims_stack(buf_out.s + pos_out); // La complexité vient de la nécessité de faire ça
      assign_delims_stack(my_, );
      pos_out += sprintf(buf_out.s + pos_out, "%*s%s", indent, "", next_line_beg);
      cur_col = cur_col - (last_space_col + 1) + indent;
      last_space_col = indent;
    }
    if (has_prefix(buf_in.s + pos_in, "\33[")) {
      in_code = true;
      int pos_in2 = pos_in + 2;
      char delim[ARRAY_SIZE(*delims_stack)];
      int sub_pos;
      while (sscanf(buf_in.s + pos_in2, "%[0-9]%n;%n", delim, &sub_pos, &sub_pos) == 1) {
        if (streq(delim, "0")) {
          delims_stack_len = 0;
        } else {
          delims_stack_push(delim);
        }
        pos_in2 += sub_pos;
      }
    } else if (!in_code) {
      if ((buf_in.s[pos_in] & 0xC0) != 0x80) {
        ++cur_col;
      }
      if (isspace(buf_in.s[pos_in])) {
        last_space_pos_out = pos_out;
        last_space_col = cur_col;
        assign_delims_stack(my_, );
      }
    } else if (buf_in.s[pos_in] == 'm') {
      in_code = false;
    }
    buf_out.s[pos_out] = buf_in.s[pos_in];
    ++pos_out;
  }
  if (pos_out > 0 && buf_out.s[pos_out - 1] == '\n') {
    --pos_out;
  }
  strcpy(buf_out.s + pos_out, "\33[0m");
  assign_delims_stack(, old_);
  return buf_out;
}


void Clih_printHeading(FILE * input_file, int level, string line)
{
  cstring prefix = heading_prefixes[level];
  int prefix_len = heading_prefixes_len[level];
  long before_line = ftell(input_file);
  delims_stack_push(level <= 1 ? "1;93" : level <= 2 ? "1;92" : "1");
  do {
    if (*get_hint_suffix(line) == '\0') {
      memset(line, ' ', prefix_len);
      printf("%s\n", cli_preprocess_with_wrap(line).s);
    }
    before_line = ftell(input_file);
  } while (fgets(line, BUF_LEN, input_file) != NULL && has_prefix(line, prefix) && none_of(line[prefix_len], " ."));
  delims_stack_pop();
  fseek(input_file, before_line, SEEK_SET);
}

static bool check_and_print_pre(FILE * input_file, int indent, cstring line)
{
  int pos;
  if (is_example_start(indent, line, &pos)) {
    printf("%.*s\33[36m%.*s", indent, line, pos, line + indent);
  } else if (is_pre_start(indent, line, &pos)) {
    printf("%.*s   ", indent, line);
  } else {
    return false;
  }
  delims_stack_push("37");
  printf("%s", cli_preprocess_with_delims(line + pos + indent).s);
  print_indented(input_file, indent + 1, 0, &cli_preprocess_with_delims);
  delims_stack_pop();
  return true;
}


void Clih_printHeader(FILE * input_file)
{
  parser_buf line = { "   " };
  delims_stack_push("3");
  while (fgets(line.s + 3, BUF_LEN - 3, input_file) != NULL && !streq(line.s + 3, "\n")) {
    printf("%s\n", cli_preprocess_with_wrap(line.s).s);
  }
  delims_stack_pop();
}


static void print_manual(FILE * manual, bool single_section)
{
  parser_buf line;
  int nb_empty_lines = 0, ol_count = 0;
  long end_pos = ftell(manual);
  bool first_heading = true;
  while (fgets(line.s, BUF_LEN, manual) != NULL) {
    int indent = strspn(line.s, " "), heading_level = get_heading_level(line.s);
    if (single_section && heading_level > 0) {
      if (!first_heading) {
        break;
      }
      first_heading = false;
    }
    if (line.s[0] == '\n') {
      ++nb_empty_lines;
    } else {
      end_pos = ftell(manual);
      while (nb_empty_lines > 0) {
        printf("\n");
        --nb_empty_lines;
      }
      if (heading_level > 0) {
        Clih_printHeading(manual, heading_level, line.s);
      } else if (check_and_print_pre(manual, indent, line.s)) {
      } else {
        if (is_ol_start(indent, line.s)) {
          ++ol_count;
          parser_buf buf;
          strcpy(buf.s, line.s);
          sprintf(line.s, "%*s%d. %s", indent, "", ol_count, buf.s + indent + STRING_LEN("#. "));
        } else {
          ol_count = 0;
        }
        get_indented(manual, line.s, indent);
        printf("%s\n", cli_preprocess_with_wrap(line.s).s);
      }
    }
  }
  fseek(manual, end_pos, SEEK_SET);
}

void Clih_printManualSection(FILE * manual)
{ print_manual(manual, true); }


void Clih_printHistory(FILE * history)
{
  parser_buf line;
  while (fgets(line.s, BUF_LEN, history) != NULL) {
    int indent = strspn(line.s, " "), heading_level = get_heading_level(line.s);
    if (line.s[0] == '\n') {
      printf("\n");
    } else if (heading_level > 0) {
      if (heading_level == 1) {
        Clih_printHeading(history, 1, line.s);
      } else {
        delims_stack_push("1");
        printf("%s\n", cli_preprocess_with_wrap(line.s).s);
        delims_stack_pop();
      }
    } else if (check_and_print_pre(history, indent, line.s)) {
    } else {
      get_indented(history, line.s, indent);
      printf("%s\n", cli_preprocess_with_wrap(line.s).s);
    }
  }
}


void Clih_printManual(FILE * manual, FILE * history)
{
  Clih_printHeader(manual);
  printf("\n");
  print_manual(manual, false);
  if (history != NULL) {
    printf("\n\n");
    Clih_printHistory(history);
  }
}
