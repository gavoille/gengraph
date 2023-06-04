#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>

#include <dirent.h>


typedef struct {
  char filename[1024];
  bool found;
} SourceData;

SourceData srcData[1024];
int nbSrc = 0;


void findSrcFiles(char const * dirPath)
{
  DIR * dir = opendir(dirPath);
  if (dir == NULL) {
    printf("Cannot read directory %s\n", dirPath);
    return;
  }
  struct dirent * entry;
  while ((entry = readdir(dir)) != NULL) {
    if (entry->d_name[0] == '.') {
    } else if (entry->d_type == DT_DIR) {
      char subdirPath[1024];
      sprintf(subdirPath, "%s/%s", dirPath, entry->d_name);
      findSrcFiles(subdirPath);
    } else {
      sprintf(srcData[nbSrc].filename, "%s/%s", dirPath, entry->d_name);
      ++nbSrc;
    }
  }
  closedir(dir);
}


int main(void)
{
  findSrcFiles("src");
  qsort(srcData, nbSrc, sizeof(*srcData), (int (* )(void const *, void const *))&strcmp);

  FILE * inputFile = fopen("gengraph.c", "rb");
  if (inputFile == NULL) {
    printf("Cannot read gengraph.c\n");
    exit(EXIT_FAILURE);
  }
  char line[1024], filename[1024] = "";
  size_t contentAllocLen = 4096, contentLen = 0;
  char * content = (char *)malloc(sizeof(char[contentAllocLen]));
  int nbUpdated = 0;
  content[0] = '\0';
  while (true) {
    if (fscanf(inputFile, "%1023[^\n]", line) != 1) {
      if (feof(inputFile)) {
        break;
      }
      line[0] = '\0';
    }
    fscanf(inputFile, "%*1[\n]");
    if (strncmp(line, "/////-- ", 7) == 0 || strncmp(line, "/*****-- ", 8) == 0 || strcmp(line, "--*****/") == 0) {
      if (filename[0] != '\0') {
        while (contentLen > 2 && content[contentLen - 2] == '\n') {
          --contentLen;
          content[contentLen] = '\0';
        }
        FILE * outputFile = fopen(filename, "rb");
        bool exists = false;
        size_t pos = 0;
        int crt = ' ';
        if (outputFile != NULL) {
          exists = true;
          while ((crt = fgetc(outputFile)) != EOF && pos < contentLen && (char)crt == content[pos]) {
            ++pos;
          }
          fclose(outputFile);
        }
        if (crt != EOF || pos < contentLen) {
          outputFile = fopen(filename, "wb");
          if (outputFile != NULL) {
            fputs(content, outputFile);
            fclose(outputFile);
            printf("%s %s\n", filename, exists ? "updated" : "created");
            ++nbUpdated;
          } else {
            printf("Cannot write into %s!!\n", filename);
          }
        }
      }
      if (line[0] == '/') {
        strcpy(filename, strchr(line, ' ') + 1);
        SourceData * src = bsearch(filename, srcData, nbSrc, sizeof(*srcData), (int (* )(void const *, void const *))&strcmp);
        if (src != NULL) {
          src->found = true;
        }
      } else {
        filename[0] = '\0';
      }
      fscanf(inputFile, "%*[\n]");
      content[0] = '\0';
      contentLen = 0;
    } else {
      size_t newLen = contentLen + strlen(line) + 1;
      if (newLen >= contentAllocLen) {
        contentAllocLen = newLen > contentAllocLen * 2 ? newLen : contentAllocLen * 2;
        content = (char *)realloc(content, sizeof(char[contentAllocLen]));
      }
      sprintf(content + contentLen, "%s\n", line);
      contentLen = newLen;
    }
  }
  free(content);
  fclose(inputFile);

  for (int srcNum = 0; srcNum < nbSrc; ++srcNum) {
    if (!srcData[srcNum].found) {
      printf("Remove %s? [Y/n] ", srcData[srcNum].filename);
      char answer;
      scanf("%*[ \t]");
      scanf("%c", &answer);
      if (answer != '\n') {
        scanf("%*[^\n]");
        scanf("%*1[\n]");
      }
      if (answer == '\n' || answer == 'y' || answer == 'Y' || answer == 'o' || answer == 'O') {
        remove(srcData[srcNum].filename);
        printf("%s removed\n", srcData[srcNum].filename);
        ++nbUpdated;
      }
    }
  }

  if (nbUpdated == 0) {
    printf("No file updated\n");
  }
}
