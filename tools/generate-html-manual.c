#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stdarg.h>
#include <string.h>


#define buf_len 4096

FILE * template, * manual, * history;
char line[buf_len], id[buf_len];


static inline bool none_of(char crt, char const * searched_for) {
  return strchr(searched_for, crt) == NULL && crt != '\0' && crt != '\n';
}

static inline bool has_prefix(char const * str, char const * prefix) {
  return strncmp(str, prefix, strlen(prefix)) == 0;
}

bool matches_one_of(char const * str, int nb_fields, char const * patterns[], ...)
{
  ++nb_fields;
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
#define flatten_args(...) __VA_ARGS__
#define matches_one_of(str, nb_fields, patterns, ...) \
  matches_one_of(str, nb_fields, (char const *[]){ flatten_args patterns, NULL }, __VA_ARGS__, (char[2]){})


void gen_id(char const * text)
{
  int i;
  for (i = 0; text[i] != '\0'; ++i) {
    id[i] = text[i] == ' ' ? '_' : text[i];
  }
  id[i] = '\0';
}


void trim_linefeed(void)
{
  int len = strlen(line);
  if (len > 0 && line[len - 1] == '\n') {
    line[len - 1] = '\0';
  }
}

void escape_html(void)
{
  char const * entities[][2] = { { "&", "&amp;" }, { "<", "&lt;" }, { "\"", "&quot;" } };
  int const nb_entities = sizeof(entities) / sizeof(*entities);
  char buf[buf_len];
  strcpy(buf, line);
  int pos_out = 0;
  for (int pos_in = 0; buf[pos_in] != '\0';) {
    int ent_num = 0;
    while (ent_num < nb_entities && !has_prefix(buf + pos_in, entities[ent_num][0])) {
      ++ent_num;
    }
    if (ent_num < nb_entities) {
      pos_in += strlen(entities[ent_num][0]);
      pos_out += sprintf(line + pos_out, "%s", entities[ent_num][1]);
    } else {
      line[pos_out] = buf[pos_in];
      ++pos_in;
      ++pos_out;
    }
  }
  line[pos_out] = '\0';
}

void highlight_links(void)
{
  char buf[buf_len];
  strcpy(buf, line);
  int pos_out = 0;
  for (int pos_in = 0; buf[pos_in] != '\0';) {
    if (has_prefix(buf + pos_in, "://")) {
      while (pos_in > 0 && buf[pos_in - 1] != ' ') {
        --pos_in;
        --pos_out;
      }
      char const * url_start_in = buf + pos_in;
      while (buf[pos_in] != '\0' && buf[pos_in] != ' ') {
        ++pos_in;
      }
      int url_len = buf + pos_in - url_start_in;
      pos_out += sprintf(line + pos_out, "<a href=\"%.*s\">%.*s</a>", url_len, url_start_in, url_len, url_start_in);
    } else {
      line[pos_out] = buf[pos_in];
      ++pos_in;
      ++pos_out;
    }
  }
  line[pos_out] = '\0';
}


void write_template_part(void)
{
  while (fgets(line, buf_len, template) != NULL && strcmp(line, "....\n") != 0) {
    printf("%s", line);
  }
}


void write_header(void)
{
  printf("    <address>\n");
  while (fgets(line, buf_len, manual) != NULL && strcmp(line, "\n") != 0) {
    trim_linefeed();
    escape_html();
    highlight_links();
    printf("      %s<br/>\n", line);
  }
  printf("    </address>\n");
}


void singleline_heading(int level, char const * text)
{
  gen_id(text);
  printf("\n    <h%d id=\"%s\">%s</h%d>\n", level, id, text, level);
}

void multiline_heading(int level, char const * prefix, char const * not_after_prefix) {
  int prefix_len = strlen(prefix);
  gen_id(line + prefix_len);
  printf("    <h%d id=\"%s\">\n    %s\n", level, id, line + prefix_len);
  while (fgets(line, buf_len, manual) != NULL && has_prefix(line, prefix) && none_of(line[prefix_len], not_after_prefix)) {
    trim_linefeed();
    escape_html();
    printf("      <br/>\n    %s\n", line + prefix_len);
  }
  printf("    </h%d>\n", level);
}


void write_indented(int indent, FILE * input_file)
{
  while (fgets(line, buf_len, input_file) != NULL && strspn(line, " ") >= indent) {
    escape_html();
    printf("%s", line);
  }
}


void write_toc(void)
{
  int levels_stack[10] = { 0 }, cur_level_index = -1;
  printf("    <nav class=\"toc\">\n");
  #define indent ((cur_level_index + 2) * 4), ""
  while (fgets(line, buf_len, manual) != NULL) {
    int heading_level = 0, start_pos = 0;
    if (none_of(line[0], " .")) {
      heading_level = 1;
    } else if (has_prefix(line, "   ") && none_of(line[3], " ")) {
      heading_level = 2;
      start_pos = 3;
    } else if (has_prefix(line, "....")) {
      if (none_of(line[4], " .")) {
        heading_level = 3;
        start_pos = 4;
      } else if (has_prefix(line + 4, "   ") && none_of(line[7], " ")) {
        heading_level = 4;
        start_pos = 7;
      }
    }
    if (heading_level > 0) {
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
      trim_linefeed();
      escape_html();
      gen_id(line + start_pos);
      printf("%*s<li\n%*s  ><a href=\"#%s\">%s", indent, indent, id, line + start_pos);
      if (heading_level >= 3) {
        char prefix[start_pos + 1];
        sprintf(prefix, "%.*s", start_pos, line);
        while (fgets(line, buf_len, manual) != NULL && has_prefix(line, prefix)) {
          trim_linefeed();
          escape_html();
          printf(" | %s", line + start_pos);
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
  if (fgets(line, buf_len, history) != NULL) {
    trim_linefeed();
    escape_html();
    gen_id(line);
    printf("%*s<li\n%*s  ><a href=\"#%s\">%s</a>\n%*s</li>\n", indent, indent, id, line, indent);
  }
  printf("      </ul>\n    </nav>\n");
  #undef indent
}


void write_manual(void)
{
  bool usage_shown = false, in_par = false;
  while (fgets(line, buf_len, manual) != NULL && strcmp(line, "\n") != 0) {}
  while (!feof(manual)) {
    trim_linefeed();
    escape_html();
    int indent = strspn(line, " "), pos;
    bool reread = true;

    if (none_of(line[0], " .")) {
      singleline_heading(1, line);
    } else if (has_prefix(line, "   ") && none_of(line[3], " ")) {
      singleline_heading(2, line);
    } else if (has_prefix(line, "....")) {
      if (none_of(line[4], " .")) {
        multiline_heading(3, "....", " .");
      } else if (has_prefix(line + 4, "   ") && none_of(line[7], " ")) {
        multiline_heading(4, "....   ", " ");
      }

    } else if (indent >= 7 && matches_one_of(line + indent, 0, ("Ex:%n", "Ex :%n", "Ex%*[0-9]:%n", "Ex%*[0-9] :%n"), &pos)) {
      printf("    <pre>%.*s<span class=\"ex\">%.*s</span>%s\n", indent, line, pos, line + indent, line + pos + indent);
      write_indented(indent + 1, manual);
      reread = false;
      printf("</pre>\n");

    } else if (indent >= 7 && matches_one_of(line + indent, 0, ("!!!%n"), &pos)) {
      printf("    <pre>%.*s   %s\n", indent, line, line + indent + pos);
      write_indented(indent + 1, manual);
      reread = false;
      printf("</pre>\n");

    } else if (indent >= 7 && has_prefix(line + indent, "• ")) {
      int prefix_len = strlen("• ");
      printf("    <ul>\n      <li>\n%.*s  %s\n", indent, line, line + indent + prefix_len);
      char indent_and_prefix[indent + prefix_len + 1];
      sprintf(indent_and_prefix, "%*s• ", indent, "");
      while (true) {
        write_indented(indent + 2, manual);
        if (line[0] == '\n') {
          fgets(line, buf_len, manual);
          if (has_prefix(line, indent_and_prefix)) {
            escape_html();
            printf("        <br/><br/>\n      </li>\n      <li>\n%.*s  %s", indent, line, line + indent + prefix_len);
          } else {
            break;
          }
        } else if (has_prefix(line, indent_and_prefix)) {
          escape_html();
          printf("      </li>\n      <li>\n%.*s  %s", indent, line, line + indent + prefix_len);
        } else {
          break;
        }
      }
      printf("      </li>\n    </ul>\n");
      reread = false;

    } else if (line[0] == '\0') {
      if (in_par) {
        printf("    </p>\n");
        in_par = false;
      }
    } else if (!usage_shown) {
      printf("    <h3>%s</h3>\n", line + indent);
      usage_shown = true;
    } else {
      if (!in_par) {
        in_par = true;
        printf("    <p>\n");
      }
      printf("%s\n", line);
    }

    if (reread) {
      fgets(line, buf_len, manual);
    }
  }
  if (in_par) {
    printf("    </p>\n");
    in_par = false;
  }
}


void write_history(void)
{
  if (fgets(line, buf_len, history) != NULL) {
    trim_linefeed();
    escape_html();
    singleline_heading(1, line);
  }
  while (fgets(line, buf_len, history) != NULL) {
    trim_linefeed();
    escape_html();
    if (has_prefix(line, "       ") && none_of(line[7], " ")) {
      printf("    <h3>%s</h3>\n", line + 7);
    } else if (line[0] != '\0') {
      printf("    <pre>%s\n", line);
      write_indented(7, history);
      printf("</pre>\n");
    }
  }
}


int main(int argc, char const * argv[])
{
  if (argc < 4) {
    printf("Usage: %s <template.html> <manual.txt> <history.txt>\n", argv[0]);
    exit(EXIT_FAILURE);
  }
  template = fopen(argv[1], "rb"),
    manual = fopen(argv[2], "rb"),
    history = fopen(argv[3], "rb");
  if (template == NULL || manual == NULL || history == NULL) {
    printf("Cannot read input files\n");
    exit(EXIT_FAILURE);
  }

  write_template_part();

  write_header();

  write_template_part();

  write_toc();

  rewind(manual);
  write_manual();

  rewind(history);
  write_history();

  write_template_part();

  fclose(template);
  fclose(manual);
  fclose(history);
}
