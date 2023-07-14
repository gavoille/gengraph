#include "cli_manual.h"


/*
  Pour le formatage
  -----------------
  En C, \e ne marche pas, il faut utiliser \33.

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
    Possibilités : <mode> entre 0 et 9 ; <cible><couleur> avec couleur entre 0 et 7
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


static InitReplacementData(delimiters, (
    // "" en troisième cause l’ajout dans la pile dans cli_preprocessor()
    { "``", "\33[35m", "" }, { "''", "\33[35m", "" }, { "^^", "^(", ")" }, { ",,", "ˇ(", ")" },
    { "*'*", "\33[1m", "" }, { "/'/", "\33[3m", "" }, { "+'+", "\33[32m", "" },
    { "_'_", "\33[4m", "" }, { "~'~", "\33[9m", "" },
    { "/!\\", "\33[33m", "" }, { "(!)", "\33[31m", "" },
    { "[[[", "\33[34m", "", .no_escape = true }, { "]]]", .no_escape = true },
    { "[[", "", .no_escape = true }, { "]]", "", .no_escape = true }, { "[", "[" }, { "]", "]" },
  ), "\\");
static char delims_stack[12][8];
static int delims_stack_len = 0;


void delims_stack_push(cstring formatting_code)
{
  assert(delims_stack_len < ARRAY_SIZE(delims_stack));
  sprintf(delims_stack[delims_stack_len], "%.*s", (int)(ARRAY_SIZE(*delims_stack) - 1), formatting_code);
  ++delims_stack_len;
}

void delims_stack_pop()
{
  assert(delims_stack_len > 0);
  --delims_stack_len;
}

int sprint_delims_stack(string buf)
{
  int pos = sprintf(buf, "\33[0");
  for (int i = 0; i < delims_stack_len; ++i) {
    pos += sprintf(buf + pos, ";%s", delims_stack[i]);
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
        assert(delims_stack_len < ARRAY_SIZE(delims_stack));
        sprintf(delims_stack[delims_stack_len], "%.*s", (int)(strlen(unit->dest) - 3), unit->dest + 2);
        ++delims_stack_len;
      } else {
        delims_stack_pop();
        replState.dest += sprint_delims_stack(replState.dest);
      }
    }
  }
  if (replState.dest > buf.s && replState.dest[-1] == '\n') {
    sprintf(replState.dest - 1, "\33[0m\n");
  } else {
    sprintf(replState.dest, "\33[0m");
  }
  return buf;
}

parser_buf surround_with_delims(cstring text)
{
  parser_buf buf;
  int pos = sprint_delims_stack(buf.s), len = strlen(text);
  if (len > 0 && text[len - 1] == '\n') {
    sprintf(buf.s + pos, "%.*s\33[0m\n", len - 1, text);
  } else {
    sprintf(buf.s + pos, "%s\33[0m", text);
  }
  return buf;
}

parser_buf cli_preprocess_in_delims(cstring text)
{
  return surround_with_delims(cli_preprocessor(text).s);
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
    printf("%*s", prefix_len, "");
    if (level == 3 && none_of(line.s[prefix_len], "-?[`")) {
      print_between_patterns(line.s + prefix_len,
        ("\33[33;1m", "%*s", "\33[0;1m", "%*[^(\n]", "\33[2;3m", "(= ", "\33[33m", "%*[^ )\n]", "\33[0;1;2;3m", "%*[^\n]"),
        "\33[0m\n");
    } else {
      printf("%s", cli_preprocessor(line.s + prefix_len).s);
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
  printf("%s", cli_preprocess_in_delims(line + pos + indent).s);
  print_indented(input_file, indent + 1, 0, &cli_preprocess_in_delims);
  delims_stack_pop();
  return true;
}


void print_header(FILE * input_file)
{
  parser_buf line;
  printf("%s", cli_preprocessor("/'/").s);
  while (fgets(line.s, BUF_LEN, input_file) != NULL && strcmp(line.s, "\n") != 0) {
    printf("   %s", cli_preprocessor(line.s).s);
  }
  printf("\n%s", cli_preprocessor("/'/").s);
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
      } else if (is_ul_start(indent, line.s)) {
        printf("%.*s\33[33m• \33[0m%s", indent, line.s, cli_preprocessor(line.s + indent + strlen("• ")).s);
      } else {
        printf("%s", cli_preprocessor(line.s).s);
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
    if (indent == heading_prefixes_len[2] && none_of(line.s[heading_prefixes_len[2]], " ")) {
      delims_stack_push("1");
      printf("%s", cli_preprocessor(line.s).s);
      delims_stack_pop();
    } else if (has_prefix(line.s + indent, "- ")) {
      printf("%.*s\33[33m• \33[0m%s", indent, line.s, cli_preprocessor(line.s + indent + strlen("- ")).s);
    } else if (check_and_print_pre(history, indent, line.s)) {
    } else {
      printf("%s", cli_preprocessor(line.s).s);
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
