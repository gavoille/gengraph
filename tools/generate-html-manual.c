#include "manual_parsing.h"


text_processor escape_html, gen_html_id;


static InitReplacementData(delimiters, (
    { "``", "<code>", "</code>" }, { "''", "", "" },
    { "^^", "<sup>", "</sup>" }, { ",,", "<sub>", "</sub>" },
    { "*'*", "<strong>", "</strong>" }, { "/'/", "<em>", "</em>" }, { "+'+", "<big>", "</big>" },
    { "_'_", "<u>", "</u>" }, { "~'~", "<s>", "</s>" },
    { "/!\\", "<span class=\"warning\">", "</span>" }, { "(!)" },
    { "[[[", "<a href=\"%s\">", "</a>", &escape_html }, { "]]]" },
    { "[[", "<a href=\"#%s\">", "</a>", &gen_html_id }, { "]]" },
  ), "\\", &escape_html);

static bool links_in_queries = true;


parser_buf escape_html(cstring text)
{
  InitReplacementData(entities, ({ "&", "&amp;" }, { "<", "&lt;" }, { "\"", "&quot;" }));
  return replace_all(text, &entities);
}

parser_buf gen_html_id(cstring text)
{
  parser_buf buf1 = replace_all(text, &remove_delimiters), buf2;
  get_option_case(&(OptionCasesState){ buf1.s, buf2.s, .canonical = true, .spaces2us = true });
  return escape_html(buf2.s);
}

parser_buf format_query(cstring text)
{
  parser_buf buf, word, id;
  cstring word_end = strchr(text, ' ');
  if (word_end == NULL) {
    strcpy(word.s, text);
  } else {
    sprintf(word.s, "%.*s", (int)(word_end - text), text);
  }
  int pos;
  if (links_in_queries) {
    get_option_case(&(OptionCasesState){ word.s, id.s, .canonical = true, .spaces2us = true });
    pos = sprintf(buf.s, "<span class=\"query\"><a href=\"#%s\">%s</a>", id.s, word.s);
  } else {
    pos = sprintf(buf.s, "<span class=\"query\"><span>%s</span>", word.s);
  }
  if (word_end != NULL) {
    cstring params_end = strstr(word_end, " (= ");
    if (params_end == NULL) {
      pos += sprintf(buf.s + pos, "%s", word_end);
    } else {
      pos += sprintf(buf.s + pos, "%.*s<span class=\"equiv\"> (= ", (int)(params_end - word_end), word_end);
      cstring equiv = params_end + STRING_LEN(" (= ");
      word_end = strpbrk(equiv, " )");
      sprintf(word.s, "%.*s", (int)(word_end - equiv), equiv);
      if (links_in_queries) {
        get_option_case(&(OptionCasesState){ word.s, id.s, .canonical = true, .spaces2us = true });
        pos += sprintf(buf.s + pos, "<a href=\"#%s\">%s</a>", id.s, word.s);
      } else {
        pos += sprintf(buf.s + pos, "<span>%s</span>", word.s);
      }
      pos += sprintf(buf.s + pos, "%s</span>", word_end);
    }
  }
  sprintf(buf.s + pos, "</span>");
  return buf;
}

parser_buf html_preprocessor(cstring text)
{
  parser_buf buf;
  ReplacementState replState = { text, buf.s };
  ReplUnit * unit;
  while ((unit = replace(&replState, &delimiters)) != NULL) {
    if (streq(unit->src, "''") && !unit->is_open) {
      string query = unit->opening_start_in_dest;
      replState.dest = query + sprintf(query, "%s", format_query(query).s);
    }
  }
  return buf;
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

void print_heading(FILE * input_file, int level, long pos_in_file, cstring base_id)
{
  cstring prefix = heading_prefixes[level];
  int prefix_len = heading_prefixes_len[level];
  bool first_case = true;
  parser_buf line;
  fseek(input_file, pos_in_file, SEEK_SET);
  while (fgets(line.s, BUF_LEN, input_file) != NULL && has_prefix(line.s, prefix) && none_of(line.s[prefix_len], " .") &&
      *get_hint_suffix(line.s) == '\0') {
    trim_linefeed(line.s);
    parser_buf id_in_buf = replace_all(line.s + prefix_len, &remove_delimiters), id_out_buf;
    OptionCasesState state = { id_in_buf.s, id_out_buf.s, .canonical = true, .spaces2us = true };
    while (get_option_case(&state)) {
      parser_buf id = escape_html(id_out_buf.s);
      if (first_case) {
        first_case = false;
      } else if (id.s[0] != '\0' && (base_id == NULL || !streq(id.s, base_id))) {
        printf("\n    <div id=\"%s\"></div>", id.s);
      }
    }
  }
  fseek(input_file, pos_in_file, SEEK_SET);
  fgets(line.s, BUF_LEN, input_file);
  trim_linefeed(line.s);
  printf("\n    <h%d id=\"%s\">\n      %s", level, gen_html_id(line.s + prefix_len).s, html_preprocessor(line.s + prefix_len).s);
  long before_line = ftell(input_file);
  while (fgets(line.s, BUF_LEN, input_file) != NULL && has_prefix(line.s, prefix) && none_of(line.s[prefix_len], " .")) {
    if (*get_hint_suffix(line.s) == '\0') {
      trim_linefeed(line.s);
      printf("<br/>\n      %s", html_preprocessor(line.s + prefix_len).s);
    }
    before_line = ftell(input_file);
  }
  printf("\n    </h%d>\n", level);
  fseek(input_file, before_line, SEEK_SET);
}

bool check_and_print_pre(FILE * input_file, int indent, parser_buf line)
{
  int pos, indent_to_remove = indent;
  if (is_example_start(indent, line.s, &pos)) {
    printf("    <pre class=\"ex\"><span class=\"ex\">%.*s</span>  ", pos, line.s + indent);
    indent_to_remove -= 2;
  } else if (is_pre_start(indent, line.s, &pos)) {
    printf("    <pre>%*s", pos - 1, "");
    ++indent_to_remove;
  } else {
    return false;
  }
  printf("%s", html_preprocessor(line.s + pos + indent).s);
  print_indented(input_file, indent + 1, indent_to_remove, &html_preprocessor);
  printf("</pre>\n");
  return true;
}


void print_template_part(FILE * input_file)
{
  parser_buf line;
  while (fgets(line.s, BUF_LEN, input_file) != NULL && !streq(line.s, "....\n")) {
    printf("%s", line.s);
  }
}


void print_metadata(FILE * input_file)
{
  parser_buf line;
  if (fgets(line.s, BUF_LEN, input_file) != NULL) {
    trim_linefeed(line.s);
    cstring title_end_ptr = strstr(line.s, " – ");
    int title_end_pos = title_end_ptr == NULL ? strlen(line.s) : title_end_ptr - line.s;
    printf("  <title>%.*s</title>\n", title_end_pos, line.s);
  }
}


void print_header(FILE * input_file)
{
  parser_buf line;
  printf("    <address>\n");
  while (fgets(line.s, BUF_LEN, input_file) != NULL && !streq(line.s, "\n")) {
    trim_linefeed(line.s);
    printf("      %s<br/>\n", html_preprocessor(line.s).s);
  }
  printf("    </address>\n");
}


void print_toc(FILE * manual, FILE * history)
{
  parser_buf line;
  int levels_stack[10] = {}, cur_level_index = -1;
  links_in_queries = false;
  #define indent ((cur_level_index + 2) * 4), ""
  printf("    <nav class=\"toc\">\n");
  while (fgets(line.s, BUF_LEN, manual) != NULL) {
    int heading_level = get_heading_level(line.s);
    if (heading_level > 0) {
      if (cur_level_index < 0 || levels_stack[cur_level_index] < heading_level) {
        printf("%*s  <ul>\n", indent);
        ++cur_level_index;
        levels_stack[cur_level_index] = heading_level;
      } else {
        while (levels_stack[cur_level_index] > heading_level) {
          printf("%*s</li>\n", indent);
          --cur_level_index;
          printf("%*s  </ul>\n", indent);
        }
        printf("%*s</li>\n", indent);
      }
      trim_linefeed(line.s);
      int prefix_len = heading_prefixes_len[heading_level];
      cstring text = line.s + prefix_len;
      printf("%*s<li\n%*s  ><a href=\"#%s\">%s", indent, indent, gen_html_id(text).s, html_preprocessor(text).s);
      if (heading_level >= 3) {
        while (fgets(line.s, BUF_LEN, manual) != NULL && has_prefix(line.s, heading_prefixes[heading_level]) &&
            none_of(line.s[prefix_len], " .")) {
          if (*get_hint_suffix(line.s) == '\0') {
            trim_linefeed(line.s);
            printf(" | %s", html_preprocessor(line.s + prefix_len).s);
          }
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
  if (fgets(line.s, BUF_LEN, history) != NULL) {
    trim_linefeed(line.s);
    printf("%*s<li\n%*s  ><a href=\"#%s\">%s</a>\n%*s</li>\n",
      indent, indent, gen_html_id(line.s).s, escape_html(line.s).s, indent);
  }
  printf("      </ul>\n    </nav>\n");
  #undef indent
  links_in_queries = true;
}


void print_manual(FILE * manual)
{
  parser_buf ids_stack[heading_levels_nb + 1];
  int ids_stack_len = 1;
  ids_stack[0].s[0] = '\0';
  parser_buf line;
  bool in_par = false;
  long before_line = ftell(manual);
  while (fgets(line.s, BUF_LEN, manual) != NULL) {
    int indent = strspn(line.s, " "), heading_level = get_heading_level(line.s);

    if (heading_level > 0) {
      check_needs_close(&in_par, "p");
      while (ids_stack_len < heading_level) {
        ids_stack[ids_stack_len].s[0] = '\0';
        ++ids_stack_len;
      }
      ids_stack[heading_level] = gen_html_id(line.s + heading_prefixes_len[heading_level]);
      ids_stack_len = heading_level + 1;
      print_heading(manual, heading_level, before_line, ids_stack[heading_level - 1].s);

    } else if (check_and_print_pre(manual, indent, line)) {

    } else if (is_ul_start(indent, line.s)) {
      check_needs_close(&in_par, "p");
      int prefix_len = STRING_LEN("• ");
      printf("    <ul>\n      <li>\n");
      parser_buf item_content;
      strcpy(item_content.s, line.s + indent + prefix_len);
      char indent_and_prefix[indent + prefix_len + 1];
      sprintf(indent_and_prefix, "%*s• ", indent, "");
      while (true) {
        get_indented(manual, item_content.s, indent);
        printf("        %s\n", html_preprocessor(item_content.s).s);
        before_line = ftell(manual);
        if (fgets(line.s, BUF_LEN, manual) == NULL) {
          break;
        } else if (line.s[0] == '\n') {
          before_line = ftell(manual);
          if (fgets(line.s, BUF_LEN, manual) != NULL && has_prefix(line.s, indent_and_prefix)) {
            printf("        <div class=\"space\"></div>\n      </li>\n      <li>\n");
            strcpy(item_content.s, line.s + indent + prefix_len);
          } else {
            break;
          }
        } else if (has_prefix(line.s, indent_and_prefix)) {
          printf("      </li>\n      <li>\n");
          strcpy(item_content.s, line.s + indent + prefix_len);
        } else {
          break;
        }
      }
      printf("      </li>\n    </ul>\n");
      fseek(manual, before_line, SEEK_SET);

    } else if (line.s[0] == '\n') {
      check_needs_close(&in_par, "p");
    } else {
      if (!in_par) {
        in_par = true;
        printf("    <p>\n");
      }
      get_indented(manual, line.s, indent);
      printf("      %s\n", html_preprocessor(line.s + indent).s);
    }

    before_line = ftell(manual);
  }
  check_needs_close(&in_par, "p");
}


void print_history(FILE * history)
{
  print_heading(history, 1, ftell(history), NULL);
  parser_buf line;
  bool in_par = false, in_ul = false;
  while (fgets(line.s, BUF_LEN, history) != NULL) {
    int indent = strspn(line.s, " ");
    if (indent == heading_prefixes_len[2] && none_of(line.s[heading_prefixes_len[2]], " ")) {
      check_needs_close(&in_par, "p");
      check_needs_close(&in_ul, "li,ul");
      string ending_colon = strstr(line.s, " :\n");
      if (ending_colon == NULL) {
        ending_colon = strstr(line.s, ":\n");
      }
      if (ending_colon == NULL) {
        trim_linefeed(line.s);
      } else {
        *ending_colon = '\0';
      }
      parser_buf stripped_line = replace_all(line.s + indent, &remove_delimiters), id_part = {};
      sscanf(stripped_line.s, "%[^,;: \t]", id_part.s);
      printf("    <h3 id=\"%s\">%s</h3>\n", gen_html_id(id_part.s).s, html_preprocessor(line.s + indent).s);
    } else if (check_and_print_pre(history, indent, line)) {
    } else if (is_ul_start(indent, line.s)) {
      check_needs_close(&in_par, "p");
      if (!in_ul) {
        in_ul = true;
        printf("    <ul>\n");
      } else {
        printf("      </li>\n");
      }
      printf("      <li>\n        %s", html_preprocessor(line.s + indent + STRING_LEN("• ")).s);
    } else if (line.s[0] != '\n') {
      if (!in_ul && !in_par) {
        in_par = true;
        printf("    <p>\n");
      }
      printf("%*c%s", in_ul ? 8 : 6, ' ', html_preprocessor(line.s + indent).s);
    } else {
      check_needs_close(&in_par, "p");
      check_needs_close(&in_ul, "li,ul");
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
  print_metadata(manual);
  print_template_part(template);

  rewind(manual);
  print_header(manual);
  print_template_part(template);
  print_toc(manual, history);

  rewind(manual);
  parser_buf line;
  while (fgets(line.s, BUF_LEN, manual) != NULL && !streq(line.s, "\n")) {}
  print_manual(manual);

  rewind(history);
  print_history(history);

  print_template_part(template);

  fclose(template);
  fclose(manual);
  fclose(history);
}
