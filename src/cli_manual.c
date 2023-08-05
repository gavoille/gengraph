#include "cli_manual.h"

#include <unistd.h>
#include <sys/ioctl.h>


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
    Cibles : 3 -> texte ; 4 -> fond
    Commandes Bash pour tout voir :
      for i in `seq 0 9`; do
        echo -ne '\\e['$i'm -> \e['$i'mHello, World!\e[0m\t\t'
        echo -ne '\\e[33;40;'$i'm -> \e[33;40;'$i'mHello, World!\e[0m\n'
      done
      for i in `seq 0 7`; do
        echo -ne '\\e[3'$i'm -> \e[3'$i'mHello, World!\e[0m\t\t'
        echo -ne '\\e[4'$i'm -> \e[4'$i'mHello, World!\e[0m\n'
      done

  Tableaux :
    ┌┬┬─┐
    ├┼┤ │
    └┴┴─┘
*/


struct winsize win_size = { 30, 80 };

static InitReplacementData(delimiters, (
    // "" en troisième cause l’ajout dans la pile dans cli_preprocessor()
    { "``", "\33[35m", "" }, { "''", "\33[35m", "" }, { "^^", "^(", ")" }, { ",,", "_(", ")" },
    { "*'*", "\33[1m", "" }, { "/'/", "\33[3m", "" }, { "+'+", "\33[32m", "" },
    { "_'_", "\33[4m", "" }, { "~'~", "\33[9m", "" },
    { "/!\\", "\33[33m", "" }, { "(!)", "\33[31m", "" },
    { "[[[", "\33[34m", "" }, { "]]]" }, { "[[", "" }, { "]]", "" },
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

static inline int sprint_delims_stack(string buf)
{
  int pos = sprintf(buf, "\33[0");
  for (int delim_num = 0; delim_num < delims_stack_len; ++delim_num) {
    pos += sprintf(buf + pos, ";%s", delims_stack[delim_num]);
  }
  pos += sprintf(buf + pos, "m");
  return pos;
}

parser_buf cli_preprocessor(cstring text)
{
  parser_buf buf;
  ReplacementState replState = { text, buf.s + sprint_delims_stack(buf.s) };
  int delim_num;
  while ((delim_num = replace(&replState, &delimiters)) >= 0) {
    ReplUnit * unit = &delimiters.units[delim_num];
    if (unit->closing_dest != NULL && unit->closing_dest[0] == '\0') {
      if (unit->opening_start_in_src != NULL) {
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
  return buf_in;
}

parser_buf cli_preprocess_with_wrap(cstring text)
{
  int indent = strspn(text, " ");
  parser_buf buf_in;
  int pos_in = sprint_delims_stack(buf_in.s);
  if (is_ul_start(indent, text)) {
    pos_in += sprintf(buf_in.s + pos_in, "%*s\33[33m• ", indent, "");
    pos_in += sprint_delims_stack(buf_in.s + pos_in);
    strcpy(buf_in.s + pos_in, cli_preprocessor(text + indent + STRING_LEN("• ")).s);
    indent += 2;
  } else {
    strcpy(buf_in.s + pos_in, cli_preprocessor(text).s);
  }
  parser_buf buf_out;
  int pos_out = 0, cur_col = 0, last_space_pos_out = -1, last_space_col = -1;
  bool in_code = false;
  for (pos_in = 0; buf_in.s[pos_in] != '\0'; ++pos_in) {
    if (cur_col + 1 >= win_size.ws_col && last_space_col > 0) {
      char next_line_beg[pos_out - last_space_pos_out];
      sprintf(next_line_beg, "%.*s", pos_out - (last_space_pos_out + 1), buf_out.s + last_space_pos_out + 1);
      pos_out = last_space_pos_out + sprintf(buf_out.s + last_space_pos_out, "\33[0m\n");
      pos_out += sprint_delims_stack(buf_out.s + pos_out);
      pos_out += sprintf(buf_out.s + pos_out, "%*s%s", indent, "", next_line_beg);
      cur_col = cur_col - (last_space_col + 1) + indent;
      last_space_col = 0;
    }
    if (has_prefix(buf_in.s + pos_in, "\33[")) {
      in_code = true;
    } else if (!in_code) {
      if ((buf_in.s[pos_in] & 0xC0) != 0x80) {
        ++cur_col;
      }
      if (isspace(buf_in.s[pos_in])) {
        last_space_pos_out = pos_out;
        last_space_col = cur_col;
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
  sprintf(buf_out.s + pos_out, "\33[0m");
  return buf_out;
}


void _print_between_patterns(cstring str, int nb_patterns, cstring seps_and_pats[][2], cstring end_str)
{
  for (int pat_num = 0; pat_num < nb_patterns; ++pat_num) {
    printf("%s", seps_and_pats[pat_num][0]);
    char pattern[strlen(seps_and_pats[pat_num][1]) + 3];
    sprintf(pattern, "%s%%n", seps_and_pats[pat_num][1]);
    int len = -1;
    sscanf(str, pattern, &len);
    // On arrête de mettre les délimiteurs dès qu’on a un motif qui ne correspond pas
    if (len < 0) {
      break;
    }
    printf("%.*s", len, str);
    str += len;
  }
  printf("%s", end_str);
}


void print_heading(FILE * input_file, int level, parser_buf line)
{
  cstring prefix = heading_prefixes[level];
  int prefix_len = heading_prefixes_len[level];
  long before_line = ftell(input_file);
  delims_stack_push(level <= 1 ? "1;33" : level <= 2 ? "1;32" : "1");
  do {
    if (*get_hint_suffix(line.s) == '\0') {
      printf("%*s", prefix_len, "");
      if (level == 3 && none_of(line.s[prefix_len], "-?[`")) {
        print_between_patterns(line.s + prefix_len,
          ("\33[33;1m", "%*s", "\33[0;1m", "%*[^(\n]", "\33[2;3m", "(= ", "\33[33m", "%*[^ )\n]", "\33[0;1;2;3m", "%*[^\n]"),
          "\33[0m\n");
      } else {
        printf("%s\n", cli_preprocess_with_wrap(line.s + prefix_len).s);
      }
    }
    before_line = ftell(input_file);
  } while (fgets(line.s, BUF_LEN, input_file) != NULL && has_prefix(line.s, prefix) && none_of(line.s[prefix_len], " ."));
  delims_stack_pop();
  fseek(input_file, before_line, SEEK_SET);
}

bool check_and_print_pre(FILE * input_file, int indent, cstring line)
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


void print_header(FILE * input_file)
{
  parser_buf line;
  cli_preprocessor("/'/");
  while (fgets(line.s, BUF_LEN, input_file) != NULL && !streq(line.s, "\n")) {
    printf("   %s\n", cli_preprocess_with_wrap(line.s).s);
  }
  cli_preprocessor("/'/");
}


void print_manual(FILE * manual, int min_indent)
{
  parser_buf line;
  int nb_empty_lines = 0;
  long end_pos = ftell(manual);
  while (fgets(line.s, BUF_LEN, manual) != NULL && (line.s[0] == '\n' || strspn(line.s, " .") >= min_indent)) {
    int indent = strspn(line.s, " "), heading_level = get_heading_level(line.s);
    if (line.s[0] == '\n') {
      ++nb_empty_lines;
    } else {
      end_pos = ftell(manual);
      while (nb_empty_lines > 0) {
        printf("\n");
        --nb_empty_lines;
      }
      if (heading_level > 0) {
        print_heading(manual, heading_level, line);
      } else if (check_and_print_pre(manual, indent, line.s)) {
      } else {
        get_indented(manual, line.s, indent);
        printf("%s\n", cli_preprocess_with_wrap(line.s).s);
      }
    }
  }
  fseek(manual, end_pos, SEEK_SET);
}


void print_history(FILE * history)
{
  parser_buf line;
  if (fgets(line.s, BUF_LEN, history) != NULL) {
    print_heading(history, 1, line);
  }
  while (fgets(line.s, BUF_LEN, history) != NULL) {
    int indent = strspn(line.s, " ");
    if (line.s[0] == '\n') {
      printf("\n");
    } else if (indent == heading_prefixes_len[2] && none_of(line.s[heading_prefixes_len[2]], " ")) {
      delims_stack_push("1");
      printf("%s\n", cli_preprocess_with_wrap(line.s).s);
      delims_stack_pop();
    } else if (check_and_print_pre(history, indent, line.s)) {
    } else {
      get_indented(history, line.s, indent);
      printf("%s\n", cli_preprocess_with_wrap(line.s).s);
    }
  }
}


void _print_manual_section(FILE * manual, long section_pos, bool only_heading)
{
  parser_buf line;
  fseek(manual, section_pos, SEEK_SET);
  fgets(line.s, BUF_LEN, manual);
  int heading_level = get_heading_level(line.s);
  print_heading(manual, heading_level, line);
  if (!only_heading) {
    print_manual(manual, heading_prefixes_len[heading_level] + 1);
  }
}

void print_full_manual(FILE * manual, FILE * history)
{
  print_header(manual);
  print_manual(manual, 0);
  if (history != NULL) {
    printf("\n\n");
    print_history(history);
  }
}
