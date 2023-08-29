#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>

#include <unistd.h>


typedef struct {
  char filename[256];
  int lineNum;
} SourceData;

SourceData srcDataBase[1024], * srcDataPtr[1024];
int nbSrc = 0;


typedef int compareFunc(void const *, void const *);

int compareSourceData(SourceData * const * sd1, SourceData * const * sd2)
{ return strcmp((*sd1)->filename, (*sd2)->filename); }


int main(int argc, char * argv[])
{
  if (argc < 2) {
    printf("Arguments are missing\n");
  }

  FILE * inputFile = fopen("gengraph.c", "rb");
  if (inputFile == NULL) {
    printf("Cannot read gengraph.c\n");
    exit(EXIT_FAILURE);
  }
  char line[1024];
  for (int lineNum = 1; ; ++lineNum) {
    if (fscanf(inputFile, "%1023[^\n]", line) != 1) {
      if (feof(inputFile)) {
        break;
      }
      line[0] = '\0';
    }
    fscanf(inputFile, "%*1[\n]");
    if (strncmp(line, "/////-- ", 7) == 0 || strncmp(line, "/*****-- ", 8) == 0) {
      strcpy(srcDataBase[nbSrc].filename, strchr(line, ' ') + 1);
      while (fscanf(inputFile, "%1[\n]", line) == 1) {
        ++lineNum;
      }
      srcDataBase[nbSrc].lineNum = lineNum;
      srcDataPtr[nbSrc] = &srcDataBase[nbSrc];
      ++nbSrc;
    }
  }
  fclose(inputFile);
  qsort(srcDataPtr, nbSrc, sizeof(*srcDataPtr), (compareFunc *)&compareSourceData);

  int pipeFd[2];
  pipe(pipeFd);
  if (fork() != 0) {
    dup2(pipeFd[0], STDIN_FILENO);
    close(pipeFd[0]);
    close(pipeFd[1]);
    while (!feof(stdin)) {
      int crt;
      while (crt = getchar(), crt == '\n' || crt == ' ' || crt == '\t') {
        putchar(crt);
      }
      ungetc(crt, stdin);
      char word[256] = "";
      scanf("%[^ \t\n]", word);
      char const * colon1, * colon2, * filename;
      if ((filename = strstr(word, "src/")) != NULL && (colon1 = strchr(filename, ':')) != NULL &&
         (colon2 = strchr(colon1 + 1, ':')) != NULL) {
        char const * colon3 = strchr(colon2 + 1, ':');
        SourceData curFile, * curFilePtr = &curFile;
        sprintf(curFile.filename, "%.*s", (int)(colon1 - filename), filename);
        SourceData * * srcPtr =
            (SourceData * *)bsearch(&curFilePtr, srcDataPtr, nbSrc, sizeof(*srcDataPtr), (compareFunc *)&compareSourceData);
        if (srcPtr == NULL) {
          fprintf(stderr, "(not in gengraph.c??""?)\n");
        } else {
          fprintf(stderr, colon3 != NULL ? "\33[0;33;1m(gengraph.c:%d:%d)\33[0m\n" : "\33[0;33;1m(gengraph.c:%d)\33[0m\n",
            (*srcPtr)->lineNum + atoi(colon1 + 1), atoi(colon2 + 1));
        }
      }
      printf("%s", word);
      while (crt = getchar(), crt != '\n' && crt != EOF) {
        putchar(crt);
      }
      if (crt != EOF) {
        putchar(crt);
      }
    }
  } else {
    dup2(pipeFd[1], STDERR_FILENO);
    close(pipeFd[0]);
    close(pipeFd[1]);
    execvp(argv[1], argv + 1);
    fprintf(stderr, "Unable to run %s!\n", argv[1]);
    exit(EXIT_FAILURE);
  }
}
