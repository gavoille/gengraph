#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>


int main(void)
{
  FILE * input_file = fopen("gengraph.c", "rb");
  if (input_file == NULL) {
    printf("Cannot read gengraph.c\n");
    exit(EXIT_FAILURE);
  }
  char line[1024], filename[1024] = "";
  size_t content_alloc_len = 4096, content_len = 0;
  char * content = (char *)malloc(sizeof(char[content_alloc_len]));
  int nb_updated = 0;
  content[0] = '\0';
  while (true) {
    if (fscanf(input_file, "%1023[^\n]", line) != 1) {
      if (feof(input_file)) {
        break;
      }
      line[0] = '\0';
    }
    fscanf(input_file, "%*1[\n]");
    if (strncmp(line, "/////-- ", 7) == 0 || strncmp(line, "/*****-- ", 8) == 0 || strcmp(line, "--*****/") == 0) {
      if (filename[0] != '\0') {
        while (content_len > 2 && content[content_len - 2] == '\n') {
          --content_len;
          content[content_len] = '\0';
        }
        FILE * output_file = fopen(filename, "rb");
        bool exists = false;
        size_t pos = 0;
        char crt = ' ';
        if (output_file != NULL) {
          exists = true;
          while ((crt = fgetc(output_file)) != EOF && pos < content_len && crt == content[pos]) {
            ++pos;
          }
          fclose(output_file);
        }
        if (crt != EOF || pos < content_len) {
          output_file = fopen(filename, "wb");
          if (output_file != NULL) {
            fputs(content, output_file);
            fclose(output_file);
            printf("%s %s\n", filename, exists ? "updated" : "created");
          } else {
            printf("Cannot write into %s!!\n", filename);
          }
          ++nb_updated;
        }
      }
      if (line[0] == '/') {
        strcpy(filename, strchr(line, ' ') + 1);
      } else {
        filename[0] = '\0';
      }
      fscanf(input_file, "%*[\n]");
      content[0] = '\0';
      content_len = 0;
    } else {
      size_t new_len = content_len + strlen(line) + 1;
      if (new_len >= content_alloc_len) {
        content_alloc_len = new_len > content_alloc_len * 2 ? new_len : content_alloc_len * 2;
        content = (char *)realloc(content, sizeof(char[content_alloc_len]));
      }
      sprintf(content + content_len, "%s\n", line);
      content_len = new_len;
    }
  }
  free(content);
  fclose(input_file);
  if (nb_updated == 0) {
    printf("No file updated\n");
  }
}
