#ifndef GENGRAPH_CLI_SEED_H
#define GENGRAPH_CLI_SEED_H


#include <gengraph/query.h>
#include <gengraph/util/misc.h>


void InitMainSeed(void);

void InitQuerySubSeeds(query * Q);
void InitQuerySeeds(query * Q);


#endif
