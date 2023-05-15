#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>

int main()
{
  char line[1024], filename[1024] = "";
  size_t content_alloc_len = 4096, content_len = 0;
  char * content = (char *)malloc(sizeof(char[content_alloc_len]));
  content[0] = '\0';
  while (true) {
    if (scanf("%1023[^\n]", line) != 1) {
      line[0] = '\0';
    }
    scanf("%*c");
    if (feof(stdin)) {
      break;
    }
    if (strncmp(line, "/////-- ", 7) == 0 || strncmp(line, "/*****-- ", 8) == 0 || strcmp(line, "--*****/") == 0) {
      if (filename[0] != '\0') {
        while (content_len > 2 && content[content_len - 2] == '\n') {
          --content_len;
          content[content_len] = '\0';
        }
        FILE * file = fopen(filename, "rb");
        bool exists = false;
        size_t pos = 0;
        char crt = ' ';
        if (file != NULL) {
          exists = true;
          while ((crt = fgetc(file)) != EOF && pos < content_len && crt == content[pos]) {
            ++pos;
          }
          fclose(file);
        }
        if (crt != EOF || pos < content_len) {
          file = fopen(filename, "wb");
          if (file != NULL) {
            fputs(content, file);
            fclose(file);
            printf("%s %s\n", filename, exists ? "updated" : "created");
          } else {
            printf("Cannot write into %s!!\n", filename);
          }
        }
      }
      if (line[0] == '/') {
        strcpy(filename, strchr(line, ' ') + 1);
      } else {
        filename[0] = '\0';
      }
      content[0] = '\0';
      content_len = 0;
    } else if (content[0] != '\0' || line[0] != '\0') {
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
}
