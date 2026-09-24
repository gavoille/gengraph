#ifndef GENGRAPH_TEST_COMMON_H
#define GENGRAPH_TEST_COMMON_H


#include <gengraph/query.h>
#include <gengraph-cli/args/args.h>
#include <gengraph-cli/command/command.h>


/* init.c */

void InitTest(char const * title);
void DeinitTest(void);

void ChangeMainSeed(uint64_t seed);

void ClearStacks(void);

fixed_str ChangeFilename(char const * origPath, char const * newFilename);

void PrintQueryParam(query * Q, int indent);
void PrintCommandData(command_data * C, int indent);



#define Run(...) \
  do { \
    char const * argv[] = { "gengraph", __VA_ARGS__ }; \
    ARGS.argc = array_len(argv); \
    ARGS.argv = argv; \
    ParseArgs(1, ARGS.argc); \
  } while (false)


/* test.c */

void EnsureSameGraph(query * Q1, query * Q2);
void EnsureSameQuery(query * Q1, query * Q2);
void EnsureIsomorphic(query * Q1, query * Q2);
void QuickCheckISub(query * Q1, query * Q2, int const vAssoc[], int nbChecks);
void EnsureConnected(query * Q);

void RawEnsureGroupSeps(int nbQueries, int nbSeps, group_separator const seps[nbSeps]);
#define EnsureGroupSeps(nbQueries, ...) \
  RawEnsureGroupSeps(nbQueries, lit_array_len(group_separator const, __VA_ARGS__), (group_separator const[])__VA_ARGS__)


#endif
