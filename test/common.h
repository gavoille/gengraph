#ifndef GENGRAPH_TEST_COMMON_H
#define GENGRAPH_TEST_COMMON_H


#include <gengraph/query.h>
#include <gengraph-cli/args.h>


void InitTest(cstring title);
void DeinitTest(void);

void ChangeMainSeed(uint64_t seed);

void PopLastQuery(query * Q, graph * G);

fixed_str ChangeFilename(char const * origPath, char const * newFilename);


#define Run(...) \
  do { \
    cstring argv[] = { "gengraph", __VA_ARGS__ }; \
    ARGS.argc = array_len(argv); \
    ARGS.argv = argv; \
    ParseArgs(1, ARGS.argc); \
  } while (false)


void EnsureSameGraph(query * Q1, query * Q2, bool initEnd);
void EnsureIsomorphic(query * Q1, query * Q2, bool initEnd);

void QuickCheckISub(query * Q1, query * Q2, int const vAssoc[], int nbChecks);

void RawEnsureGroupStates(int nbQueries, int nbGroups, group_info const groups[nbGroups]);
#define EnsureGroupStates(nbQueries, ...) \
  RawEnsureGroupStates(nbQueries, lit_array_len(group_info const, __VA_ARGS__), (group_info const[])__VA_ARGS__)



#endif
