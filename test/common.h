#ifndef GENGRAPH_TEST_COMMON_H
#define GENGRAPH_TEST_COMMON_H


#include <gengraph/query.h>
#include <gengraph-cli/args.h>


void InitTest(cstring title);
void DeinitTest(void);

void ChangeMainSeed(uint64_t seed);

void PopLastQuery(query * Q, graph * G);


#define Run(...) \
  do { \
    cstring argv[] = { "gengraph", __VA_ARGS__ }; \
    ARGS.argc = ARRAY_SIZE(argv); \
    ARGS.argv = argv; \
    ParseArgs(1, ARGS.argc); \
  } while (false)


#endif
