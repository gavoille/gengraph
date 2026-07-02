#include "args_query.h"
#include <gengraph/graphs/graphs.h>


static query_config const opConfs[] = {
};


query * ParseOperationArgs(void)
{ return ParseQueryArgs(array_len(opConfs), opConfs); }
