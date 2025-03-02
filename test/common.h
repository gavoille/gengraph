#ifndef GENGRAPH_TEST_COMMON_H
#define GENGRAPH_TEST_COMMON_H


#include <gengraph/query.h>
#include <gengraph-cli/args.h>


void InitTest(cstring title);
void DeinitTest(void);

void ChangeMainSeed(uint64_t seed);

void PopLastQuery(query * Q, graph * G);

cmd_string ChangeFilename(char const * origPath, char const * newFilename);


#define Run(...) \
  do { \
    cstring argv[] = { "gengraph", __VA_ARGS__ }; \
    ARGS.argc = array_len(argv); \
    ARGS.argv = argv; \
    ParseArgs(1, ARGS.argc); \
  } while (false)


void EnsureSameGraph(query * Q1, query * Q2);
void EnsureIsomorphic(query * Q1, query * Q2, bool initEnd);


#endif
