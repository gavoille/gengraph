#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>

#include <dirent.h>


typedef struct {
  char filename[256];
  bool found;
} SourceData;

SourceData srcDataBase[1024], * srcDataPtr[1024];
int nbSrc = 0;


typedef int compareFunc(void const *, void const *);

int compareSourceData(SourceData * const * sd1, SourceData * const * sd2)
{ return strcmp((*sd1)->filename, (*sd2)->filename); }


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
      size_t filenameLen = strlen(entry->d_name);
      if (filenameLen < 2 ||
          (strcmp(entry->d_name + filenameLen - 2, ".c") != 0 &&
            strcmp(entry->d_name + filenameLen - 2, ".h") != 0)) {
        continue;
      }
      sprintf(srcDataBase[nbSrc].filename, "%s/%s", dirPath, entry->d_name);
      srcDataPtr[nbSrc] = &srcDataBase[nbSrc];
      ++nbSrc;
    }
  }
  closedir(dir);
}


int main(void)
{
  findSrcFiles("src");
  qsort(srcDataPtr, nbSrc, sizeof(*srcDataPtr), (compareFunc *)&compareSourceData);

  FILE * inputFile = fopen("gengraph.c", "rb");
  if (inputFile == NULL) {
    printf("Cannot read gengraph.c\n");
    exit(EXIT_FAILURE);
  }
  char line[1024];
  SourceData curFile = {};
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
      if (curFile.filename[0] != '\0') {
        while (contentLen > 2 && content[contentLen - 2] == '\n') {
          --contentLen;
          content[contentLen] = '\0';
        }
        FILE * outputFile = fopen(curFile.filename, "rb");
        bool exists = false;
        size_t pos = 0;
        int crt = ' ';
        if (outputFile != NULL) {
          exists = true;
          fseek(outputFile, 0, SEEK_END);
          if (ftell(outputFile) == (long)contentLen) {
            rewind(outputFile);
            while ((crt = fgetc(outputFile)) != EOF && pos < contentLen && (char)crt == content[pos]) {
              ++pos;
            }
            fclose(outputFile);
          }
        }
        if (crt != EOF || pos < contentLen) {
          outputFile = fopen(curFile.filename, "wb");
          if (outputFile != NULL) {
            fputs(content, outputFile);
            fclose(outputFile);
            printf("%s %s\n", curFile.filename, exists ? "updated" : "created");
            ++nbUpdated;
          } else {
            printf("Cannot write into %s!!\n", curFile.filename);
          }
        }
      }
      if (line[0] == '/') {
        strcpy(curFile.filename, strchr(line, ' ') + 1);
        SourceData * curFilePtr = &curFile, * * srcPtr =
            (SourceData * *)bsearch(&curFilePtr, srcDataPtr, nbSrc, sizeof(*srcDataPtr), (compareFunc *)&compareSourceData);
        if (srcPtr != NULL) {
          (*srcPtr)->found = true;
        }
      } else {
        curFile.filename[0] = '\0';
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
    if (!srcDataPtr[srcNum]->found) {
      printf("Remove %s? [Y/n] ", srcDataPtr[srcNum]->filename);
      char answer;
      scanf("%*[ \t]");
      scanf("%c", &answer);
      if (answer != '\n') {
        scanf("%*[^\n]");
        scanf("%*c");
      }
      if (strchr("\nyYoO", answer) != NULL) {
        remove(srcDataPtr[srcNum]->filename);
        printf("%s removed\n", srcDataPtr[srcNum]->filename);
        ++nbUpdated;
      }
    }
  }

  if (nbUpdated == 0) {
    printf("No file updated\n");
  }
}
