#include "cli_manual.h"


static InitReplacementData(delimiters, (
    // "" en troisième cause l’ajout dans la pile dans cli_preprocessor()
    { "``", "\33[35m", "" }, { "^^", "^(", ")" }, { ",,", "ˇ(", ")" },
    { "+'+", "\33[1m", "" }, { "/'/", "\33[3m", "" }, { "%'%", "\33[33m", "" },
    { "_'_", "\33[4m", "" }, { "~'~", "\33[9m", "" }, { "/!\\", "\33[31m", "" },
    { "[[[", "\33[34m", "", .no_escape = true }, { "]]]", .no_escape = true },
    { "[[", "" }, { "]]" },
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

string sprint_delims_stack(string buf)
{
  buf += sprintf(buf, "\33[0");
  for (int i = 0; i < delims_stack_len; ++i) {
    buf += sprintf(buf, ";%s", delims_stack[i]);
  }
  buf += sprintf(buf, "m");
  return buf;
}

string cli_preprocessor(string text)
{
  cstring text_ptr = text;
  parser_buf buf;
  string buf_ptr = sprint_delims_stack(buf);
  int delim_num;
  while ((delim_num = replace(&text_ptr, &buf_ptr, &delimiters)) >= 0) {
    ReplUnit * unit = &delimiters.units[delim_num];
    if (unit->closing_dest != NULL && unit->closing_dest[0] == '\0') {
      if (unit->opening_start_in_src != NULL) {
        assert(delims_stack_len < ARRAY_SIZE(delims_stack));
        sprintf(delims_stack[delims_stack_len], "%.*s", (int)(strlen(unit->dest) - 3), unit->dest + 2);
        ++delims_stack_len;
      } else {
        delims_stack_pop();
        buf_ptr = sprint_delims_stack(buf_ptr);
      }
    }
  }
  if (buf_ptr > buf && buf_ptr[-1] == '\n') {
    sprintf(buf_ptr - 1, "\33[0m\n");
  } else {
    sprintf(buf_ptr, "\33[0m");
  }
  strcpy(text, buf);
  return text;
}

string surround_with_delims(string text)
{
  parser_buf buf;
  string buf_ptr = sprint_delims_stack(buf);
  int len = strlen(text);
  if (len > 0 && text[len - 1] == '\n') {
    sprintf(buf_ptr, "%.*s\33[0m\n", len - 1, text);
  } else {
    sprintf(buf_ptr, "%s\33[0m", text);
  }
  strcpy(text, buf);
  return text;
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
    if (level == 3 && none_of(line[prefix_len], "-?[`")) {
      print_between_patterns(line + prefix_len,
        ("\33[33;1m", "%*s", "\33[0;1m", "%*[^(\n]", "\33[2;3m", "(= ", "\33[33m", "%*[^ )\n]", "\33[0;1;2;3m", "%*[^\n]"),
        "\33[0m\n");
    } else {
      printf("%s", cli_preprocessor(line + prefix_len));
    }
    before_line = ftell(input_file);
  } while (fgets(line, BUF_LEN, input_file) != NULL && has_prefix(line, prefix) && none_of(line[prefix_len], " ."));
  delims_stack_pop();
  fseek(input_file, before_line, SEEK_SET);
}

bool check_and_print_pre(FILE * input_file, int indent, parser_buf line)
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
  printf("%s", surround_with_delims(line + pos + indent));
  print_indented(input_file, indent + 1, line, &surround_with_delims);
  delims_stack_pop();
  return true;
}


void print_header(FILE * input_file)
{
  parser_buf formatter = "/'/", line;
  printf("%s", cli_preprocessor(formatter));
  while (fgets(line, BUF_LEN, input_file) != NULL && strcmp(line, "\n") != 0) {
    printf("   %s", cli_preprocessor(line));
  }
  strcpy(formatter, "/'/");
  printf("\n%s", cli_preprocessor(formatter));
}


void print_manual(FILE * manual, int min_indent)
{
  parser_buf line;
  int nb_empty_lines = 0;
  long end_pos = ftell(manual);
  while (fgets(line, BUF_LEN, manual) != NULL && (line[0] == '\n' || strspn(line, " .") >= min_indent)) {
    int indent = strspn(line, " "), heading_level = get_heading_level(line);
    if (line[0] == '\n') {
      ++nb_empty_lines;
    } else {
      end_pos = ftell(manual);
      while (nb_empty_lines > 0) {
        printf("\n");
        --nb_empty_lines;
      }
      if (heading_level > 0) {
        print_heading(manual, heading_level, line);
      } else if (check_and_print_pre(manual, indent, line)) {
      } else if (is_ul_start(indent, line)) {
        printf("%.*s\33[33m• \33[0m%s", indent, line, cli_preprocessor(line + indent + strlen("• ")));
      } else {
        printf("%s", cli_preprocessor(line));
      }
    }
  }
  fseek(manual, end_pos, SEEK_SET);
}


void print_history(FILE * history)
{
  parser_buf line;
  if (fgets(line, BUF_LEN, history) != NULL) {
    print_heading(history, 1, cli_preprocessor(line));
  }
  while (fgets(line, BUF_LEN, history) != NULL) {
    int indent = strspn(line, " ");
    if (indent == heading_prefixes_len[2] && none_of(line[heading_prefixes_len[2]], " ")) {
      delims_stack_push("1");
      printf("%s", cli_preprocessor(line));
      delims_stack_pop();
    } else if (has_prefix(line + indent, "- ")) {
      printf("%.*s\33[33m• \33[0m%s", indent, line, cli_preprocessor(line + indent + strlen("- ")));
    } else if (check_and_print_pre(history, indent, line)) {
    } else {
      printf("%s", cli_preprocessor(line));
    }
  }
}


void _print_manual_section(FILE * manual, long section_pos, bool only_heading)
{
  parser_buf line;
  fseek(manual, section_pos, SEEK_SET);
  fgets(line, BUF_LEN, manual);
  int heading_level = get_heading_level(line);
  print_heading(manual, heading_level, line);
  if (!only_heading) {
    print_manual(manual, heading_prefixes_len[heading_level] + 1);
  }
}

void print_full_manual(FILE * manual, FILE * history)
{
  print_header(manual);
  print_manual(manual, 0);
  printf("\n\n");
  print_history(history);
}
