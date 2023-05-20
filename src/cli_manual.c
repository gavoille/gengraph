#include "manual_parsing.h"


static InitReplacementData(delimiters, (
    { "``", "\33[33m", "" },
    { "+'+", "\33[1m", "" },
    { "/'/", "\33[3m", "" },
    { "_'_", "\33[4m", "" },
    { "~'~", "\33[9m", "" },
    { "^^", "^(", ")" },
    { ",,", "ˇ(", ")" },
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


void write_header(FILE * input_file)
{
  parser_buf formatter = "/'/", line;
  printf("%s", cli_preprocessor(formatter));
  while (fgets(line, BUF_LEN, input_file) != NULL && strcmp(line, "\n") != 0) {
    printf("  %s", cli_preprocessor(line));
  }
  strcpy(formatter, "/'/");
  printf("\n%s", cli_preprocessor(formatter));
}


void write_heading(FILE * input_file, int level, parser_buf line)
{
  cstring prefix = heading_prefixes[level];
  int prefix_len = heading_prefixes_len[level];
  long before_line = ftell(input_file);
  delims_stack_push("1");
  printf("%*s%s", prefix_len, "", cli_preprocessor(line + prefix_len));
  while (fgets(line, BUF_LEN, input_file) != NULL && has_prefix(line, prefix) && none_of(line[prefix_len], " .")) {
    printf("%*s%s", prefix_len, "", cli_preprocessor(line + prefix_len));
    before_line = ftell(input_file);
  }
  delims_stack_pop();
  fseek(input_file, before_line, SEEK_SET);
}

void write_manual(FILE * manual, int min_indent)
{
  parser_buf line;
  int nb_empty_lines = 0;
  while (fgets(line, BUF_LEN, manual) != NULL && (line[0] == '\n' || strspn(line, " .") >= min_indent)) {
    int indent = strspn(line, " "), heading_level = get_heading_level(line), pos;

    if (line[0] == '\n') {
      ++nb_empty_lines;
    } else {
      while (nb_empty_lines > 0) {
        printf("\n");
        --nb_empty_lines;
      }

      if (heading_level > 0) {
        write_heading(manual, heading_level, line);

      } else if (is_example_start(indent, line, &pos)) {
        printf("%.*s\33[36m%.*s", indent, line, pos, line + indent);
        delims_stack_push("37");
        printf("%s", surround_with_delims(line + pos + indent));
        write_indented(manual, indent + 1, line, &surround_with_delims);
        delims_stack_pop();

      } else if (is_pre_start(indent, line, &pos)) {
        delims_stack_push("37");
        printf("%.*s   %s", indent, line, surround_with_delims(line + indent + pos));
        write_indented(manual, indent + 1, line, &surround_with_delims);
        delims_stack_pop();

      } else if (is_ul_start(indent, line)) {
        printf("%.*s\33[33m• \33[0m%s", indent, line, cli_preprocessor(line + indent + strlen("• ")));

      } else {
        printf("%s", cli_preprocessor(line));
      }
    }
  }
  fseek(manual, -nb_empty_lines, SEEK_CUR);
}


void write_history(FILE * history)
{
  parser_buf line;
  if (fgets(line, BUF_LEN, history) != NULL) {
    write_heading(history, 1, line);
  }
  while (fgets(line, BUF_LEN, history) != NULL) {
    if (has_prefix(line, "    ") && none_of(line[4], " ")) {
      delims_stack_push("1");
      printf("%s", cli_preprocessor(line));
      delims_stack_pop();
    } else {
      printf("%s", line);
    }
  }
}


void print_full_manual(FILE * manual, FILE * history)
{
  write_header(manual);
  write_manual(manual, 0);
  printf("\n\n");
  write_history(history);
}
