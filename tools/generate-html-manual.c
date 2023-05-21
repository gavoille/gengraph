#include "manual_parsing.h"


string gen_html_id(string text);


static InitReplacementData(delimiters, (
    { "``", "<code>", "</code>" }, { "^^", "<sup>", "</sup>" }, { ",,", "<sub>", "</sub>" },
    { "+'+", "<strong>", "</strong>" }, { "/'/", "<em>", "</em>" }, { "%'%", "<big>", "</big>" },
    { "_'_", "<u>", "</u>" }, { "~'~", "<s>", "</s>" }, { "!'!", "<span class=\"warning\">", "</span>" },
    { "[[[", "<a href=\"%s\">%s", "</a>", &same_text, true }, { "]]]", .no_escape = true },
    { "[[", "<a href=\"#%s\">%s", "</a>", &gen_html_id }, { "]]" },
  ), "\\");

static parser_buf buf;


string escape_html(string text)
{
  InitReplacementData(entities, ({ "&", "&amp;" }, { "<", "&lt;" }, { "\"", "&quot;" }));
  parser_buf buf2;
  strcpy(text, replace_all(text, buf2, &entities));
  return text;
}

string html_preprocessor(string text)
{
  cstring tmp = escape_html(text);
  parser_buf buf2;
  strcpy(buf2, tmp);
  return replace_all(buf2, buf, &delimiters);
}

string gen_html_id(string text)
{
  string id = gen_id(text);
  return escape_html(id);
}


void check_needs_close(bool * is_opened, cstring tag)
{
  if (*is_opened) {
    cstring tag_end;
    while ((tag_end = strchr(tag, ',')) != NULL) {
      printf("      </%.*s>\n", (int)(tag_end - tag), tag);
      tag = tag_end + 1;
    }
    printf("    </%s>\n", tag);
    *is_opened = false;
  }
}

void print_heading(FILE * input_file, int level, parser_buf line)
{
  cstring prefix = heading_prefixes[level];
  int prefix_len = heading_prefixes_len[level];
  long before_line = ftell(input_file);
  trim_linefeed(line);
  cstring id = gen_html_id(line + prefix_len);
  printf("\n    <h%d id=\"%s\">\n      ", level, id);
  printf("%s", html_preprocessor(line + prefix_len));
  while (fgets(line, BUF_LEN, input_file) != NULL && has_prefix(line, prefix) && none_of(line[prefix_len], " .")) {
    trim_linefeed(line);
    printf("<br/>\n      %s", html_preprocessor(line + prefix_len));
    before_line = ftell(input_file);
  }
  printf("\n    </h%d>\n", level);
  fseek(input_file, before_line, SEEK_SET);
}

bool check_and_print_pre(FILE * input_file, int indent, parser_buf line)
{
  int pos;
  if (is_example_start(indent, line, &pos)) {
    printf("    <pre>%.*s<span class=\"ex\">%.*s</span>", indent, line, pos, line + indent);
  } else if (is_pre_start(indent, line, &pos)) {
    printf("    <pre>%.*s%*s", indent, line, pos, "");
  } else {
    return false;
  }
  printf("%s", escape_html(line + pos + indent));
  print_indented(input_file, indent + 1, line, &escape_html);
  printf("</pre>\n");
  return true;
}


void print_template_part(FILE * input_file)
{
  parser_buf line;
  while (fgets(line, BUF_LEN, input_file) != NULL && strcmp(line, "....\n") != 0) {
    printf("%s", line);
  }
}


void print_header(FILE * input_file)
{
  parser_buf line;
  printf("    <address>\n");
  while (fgets(line, BUF_LEN, input_file) != NULL && strcmp(line, "\n") != 0) {
    trim_linefeed(line);
    printf("      %s<br/>\n", html_preprocessor(line));
  }
  printf("    </address>\n");
}


void print_toc(FILE * manual, FILE * history)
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
      string text = line + start_pos;
      cstring id = gen_html_id(text);
      printf("%*s<li\n%*s  ><a href=\"#%s\">", indent, indent, id);
      printf("%s", html_preprocessor(text));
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
    cstring id = gen_html_id(line);
    printf("%*s<li\n%*s  ><a href=\"#%s\">", indent, indent, id);
    printf("%s</a>\n%*s</li>\n", escape_html(line), indent);
  }
  printf("      </ul>\n    </nav>\n");
  #undef indent
}


void print_manual(FILE * manual)
{
  parser_buf line;
  bool in_par = false;
  while (fgets(line, BUF_LEN, manual) != NULL) {
    int indent = strspn(line, " "), heading_level = get_heading_level(line);

    if (heading_level > 0) {
      check_needs_close(&in_par, "p");
      print_heading(manual, heading_level, line);

    } else if (check_and_print_pre(manual, indent, line)) {

    } else if (is_ul_start(indent, line)) {
      check_needs_close(&in_par, "p");
      int prefix_len = strlen("• ");
      printf("    <ul>\n      <li>\n%.*s  %s", indent, line, html_preprocessor(line + indent + prefix_len));
      char indent_and_prefix[indent + prefix_len + 1];
      sprintf(indent_and_prefix, "%*s• ", indent, "");
      long before_line;
      while (true) {
        print_indented(manual, indent + 2, line, &html_preprocessor);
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
      check_needs_close(&in_par, "p");
    } else {
      if (!in_par) {
        in_par = true;
        printf("    <p>\n");
      }
      printf("%s", html_preprocessor(line));
    }
  }
  check_needs_close(&in_par, "p");
}


void print_history(FILE * history)
{
  parser_buf line;
  if (fgets(line, BUF_LEN, history) != NULL) {
    trim_linefeed(line);
    print_heading(history, 1, line);
  }
  bool in_par = false, in_ul = false;
  while (fgets(line, BUF_LEN, history) != NULL) {
    int indent = strspn(line, " ");
    if (indent == heading_prefixes_len[2] && none_of(line[heading_prefixes_len[2]], " ")) {
      check_needs_close(&in_par, "p");
      check_needs_close(&in_ul, "li,ul");
      string ending_colon = strstr(line, ":\n");
      if (ending_colon == NULL) {
        trim_linefeed(line);
      } else {
        *ending_colon = '\0';
      }
      printf("    <h3>%s</h3>\n", html_preprocessor(line + heading_prefixes_len[2]));
    } else if (check_and_print_pre(history, indent, line)) {
    } else if (has_prefix(line + indent, "- ")) {
      check_needs_close(&in_par, "p");
      if (!in_ul) {
        in_ul = true;
        printf("    <ul>\n");
      }
      printf("      <li>\n        %s", html_preprocessor(line + indent + strlen("- ")));
    } else if (line[0] != '\n') {
      if (!in_ul && !in_par) {
        in_par = true;
        printf("    <p>\n");
      }
      printf("      %s", html_preprocessor(line));
    }
  }
  check_needs_close(&in_par, "p");
  check_needs_close(&in_ul, "li,ul");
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

  print_template_part(template);
  print_header(manual);
  print_template_part(template);
  print_toc(manual, history);

  rewind(manual);
  parser_buf line;
  while (fgets(line, BUF_LEN, manual) != NULL && strcmp(line, "\n") != 0) {}
  print_manual(manual);

  rewind(history);
  print_history(history);

  print_template_part(template);

  fclose(template);
  fclose(manual);
  fclose(history);
}
