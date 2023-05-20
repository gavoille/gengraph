#include "manual_parsing.h"


static InitReplacementData(delimiters, (
    { "``", "<code>", "</code>" },
    { "+'+", "<strong>", "</strong>" },
    { "/'/", "<em>", "</em>" },
    { "_'_", "<u>", "</u>" },
    { "~'~", "<s>", "</s>" },
    { "^^", "<sup>", "</sup>" },
    { ",,", "<sub>", "</sub>" },
    { "[[[", "<a href=\"%s\">", "</a>", &same_text, true }, { "]]]", .no_escape = true },
    { "[[", "<a href=\"#%s\">", "</a>", &gen_id }, { "]]" },
  ), "\\");

static parser_buf buf;


string escape_html(string text)
{
  InitReplacementData(entities, ({ "&", "&amp;" }, { "<", "&lt;" }, { "\"", "&quot;" }));
  return replace_all(text, buf, &entities);
}

string replace_delimiters(string text)
{
  return replace_all(text, buf, &delimiters);
}

string html_preprocessor(string text)
{
  cstring tmp = escape_html(text);
  parser_buf buf2;
  strcpy(buf2, tmp);
  return replace_delimiters(buf2);
}



void write_template_part(FILE * input_file)
{
  parser_buf line;
  while (fgets(line, BUF_LEN, input_file) != NULL && strcmp(line, "....\n") != 0) {
    printf("%s", line);
  }
}


void write_header(FILE * input_file)
{
  parser_buf line;
  printf("    <address>\n");
  while (fgets(line, BUF_LEN, input_file) != NULL && strcmp(line, "\n") != 0) {
    trim_linefeed(line);
    printf("      %s<br/>\n", html_preprocessor(line));
  }
  printf("    </address>\n");
}


void write_toc(FILE * manual, FILE * history)
{
  parser_buf line;
  int levels_stack[10] = { 0 }, cur_level_index = -1;
  printf("    <nav class=\"toc\">\n");
  #define indent ((cur_level_index + 2) * 4), ""
  while (fgets(line, BUF_LEN, manual) != NULL) {
    int heading_level = get_heading_level(line);
    if (heading_level > 0) {
      int start_pos = heading_prefixes_len[heading_level];
      bool close_item = true;
      if (cur_level_index < 0 || levels_stack[cur_level_index] < heading_level) {
        printf("%*s  <ul>\n", indent);
        ++cur_level_index;
        levels_stack[cur_level_index] = heading_level;
        close_item = false;
      } else {
        while (levels_stack[cur_level_index] > heading_level) {
          printf("%*s</li>\n", indent);
          --cur_level_index;
          printf("%*s  </ul>\n", indent);
        }
      }
      if (close_item) {
        printf("%*s</li>\n", indent);
      }
      trim_linefeed(line);
      char esc_line[BUF_LEN];
      strcpy(esc_line, escape_html(line + start_pos));
      cstring id = gen_id(esc_line);
      printf("%*s<li\n%*s  ><a href=\"#%s\">%s", indent, indent, id, replace_delimiters(esc_line));
      if (heading_level >= 3) {
        char prefix[start_pos + 1];
        sprintf(prefix, "%.*s", start_pos, line);
        while (fgets(line, BUF_LEN, manual) != NULL && has_prefix(line, prefix)) {
          trim_linefeed(line);
          printf(" | %s", html_preprocessor(line + start_pos));
        }
      }
      printf("</a>\n");
    }
  }
  while (cur_level_index > 0) {
    printf("%*s</li>\n", indent);
    --cur_level_index;
    printf("%*s  </ul>\n", indent);
  }
  printf("%*s</li>\n", indent);
  if (fgets(line, BUF_LEN, history) != NULL) {
    trim_linefeed(line);
    string esc_line = escape_html(line),
      id = gen_id(esc_line);
    printf("%*s<li\n%*s  ><a href=\"#%s\">%s</a>\n%*s</li>\n", indent, indent, id, esc_line, indent);
  }
  printf("      </ul>\n    </nav>\n");
  #undef indent
}


static inline void check_in_par(bool * in_par)
{
  if (*in_par) {
    printf("    </p>\n");
    *in_par = false;
  }
}

void write_heading(FILE * input_file, int level, parser_buf line)
{
  cstring prefix = heading_prefixes[level];
  int prefix_len = heading_prefixes_len[level];
  long before_line = ftell(input_file);
  trim_linefeed(line);
  string id = gen_id(line + prefix_len);
  printf("\n    <h%d id=\"%s\">\n      %s", level, id, html_preprocessor(line + prefix_len));
  while (fgets(line, BUF_LEN, input_file) != NULL && has_prefix(line, prefix) && none_of(line[prefix_len], " .")) {
    trim_linefeed(line);
    printf("<br/>\n      %s", html_preprocessor(line + prefix_len));
    before_line = ftell(input_file);
  }
  printf("\n    </h%d>\n", level);
  fseek(input_file, before_line, SEEK_SET);
}

void write_manual(FILE * manual)
{
  parser_buf line;
  bool usage_shown = false, in_par = false;
  while (fgets(line, BUF_LEN, manual) != NULL) {
    int indent = strspn(line, " "), heading_level = get_heading_level(line), pos;

    if (heading_level > 0) {
      write_heading(manual, heading_level, line);

    } else if (is_example_start(indent, line, &pos)) {
      printf("    <pre>%.*s<span class=\"ex\">%.*s</span>%s", indent, line, pos, line + indent, escape_html(line + pos + indent));
      write_indented(manual, indent + 1, line, &escape_html);
      printf("</pre>\n");

    } else if (is_pre_start(indent, line, &pos)) {
      printf("    <pre>%.*s   %s", indent, line, escape_html(line + indent + pos));
      write_indented(manual, indent + 1, line, &escape_html);
      printf("</pre>\n");

    } else if (is_ul_start(indent, line)) {
      check_in_par(&in_par);
      int prefix_len = strlen("• ");
      printf("    <ul>\n      <li>\n%.*s  %s", indent, line, html_preprocessor(line + indent + prefix_len));
      char indent_and_prefix[indent + prefix_len + 1];
      sprintf(indent_and_prefix, "%*s• ", indent, "");
      long before_line;
      while (true) {
        write_indented(manual, indent + 2, line, &html_preprocessor);
        before_line = ftell(manual);
        if (fgets(line, BUF_LEN, manual) == NULL) {
          break;
        } else if (line[0] == '\n') {
          before_line = ftell(manual);
          if (fgets(line, BUF_LEN, manual) != NULL && has_prefix(line, indent_and_prefix)) {
            printf("        <div class=\"space\"></div>\n      </li>\n      <li>\n%.*s  %s",
              indent, line, html_preprocessor(line + indent + prefix_len));
          } else {
            break;
          }
        } else if (has_prefix(line, indent_and_prefix)) {
          printf("      </li>\n      <li>\n%.*s  %s", indent, line, html_preprocessor(line + indent + prefix_len));
        } else {
          break;
        }
      }
      printf("      </li>\n    </ul>\n");
      fseek(manual, before_line, SEEK_SET);

    } else if (line[0] == '\n') {
      check_in_par(&in_par);
    } else if (!usage_shown) {
      trim_linefeed(line);
      printf("    <h3>%s</h3>\n", html_preprocessor(line + indent));
      usage_shown = true;
    } else {
      if (!in_par) {
        in_par = true;
        printf("    <p>\n");
      }
      printf("%s", html_preprocessor(line));
    }
  }
  check_in_par(&in_par);
}


void write_history(FILE * history)
{
  parser_buf line;
  if (fgets(line, BUF_LEN, history) != NULL) {
    trim_linefeed(line);
    write_heading(history, 1, line);
  }
  while (fgets(line, BUF_LEN, history) != NULL) {
    if (has_prefix(line, "    ") && none_of(line[4], " ")) {
      trim_linefeed(line);
      printf("    <h3>%s</h3>\n", html_preprocessor(line + 4));
    } else if (line[0] != '\n') {
      printf("    <pre>%s", line);
      write_indented(history, 5, line, &escape_html);
      printf("</pre>\n");
    }
  }
}


int main(int argc, cstring argv[])
{
  if (argc < 4) {
    printf("Usage: %s <template.html> <manual.txt> <history.txt>\n", argv[0]);
    exit(EXIT_FAILURE);
  }
  FILE * template = fopen(argv[1], "rb"),
    * manual = fopen(argv[2], "rb"),
    * history = fopen(argv[3], "rb");
  if (template == NULL || manual == NULL || history == NULL) {
    printf("Cannot read input files\n");
    exit(EXIT_FAILURE);
  }

  write_template_part(template);
  write_header(manual);
  write_template_part(template);
  write_toc(manual, history);

  rewind(manual);
  parser_buf line;
  while (fgets(line, BUF_LEN, manual) != NULL && strcmp(line, "\n") != 0) {}
  write_manual(manual);

  rewind(history);
  write_history(history);

  write_template_part(template);

  fclose(template);
  fclose(manual);
  fclose(history);
}
