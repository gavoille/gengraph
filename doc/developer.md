# GenGraph developer manual

## How to add a new graph class?

There are three files to edit.

### Create your graph function

Choose a file in the folder `src/gengraph/graphs/` where you graph
function should go. It must have the right prefix: `base` or `directed`.
The files `base.c` and `directed.c` can gather small graph functions.
Note that there is also `fixed.c` for constant graphs using a specific
API. If you create a new file, include `common.h` in it.

Create a function for your graph. The usual template is this one:
```c
int name_of_your_graph(query * Q)
{
  switch (Q->code) {
  case QUERY_INIT:
    RET_n(0);
  case QUERY_ADJ:
    RET_a(false);
  }
  return 1;
}
```

Only these two codes are mandatory. The possible codes are described in
the following table.

| Code | Specific input | Output | Description |
|:----:|:--------------:|:------:|-------------|
| `QUERY_INIT` | None | `Q->n` | Checks validity of arguments, initializes and returns the number of vertices. |
| `QUERY_REINIT` | None | None | Reinitializes local data, for a new sequence of `QUERY_EDGE` calls. |
| `QUERY_ADJ` | `Q->i`, `Q->j` | `Q->a` | Tells if the two vertices are adjacent. |
| `QUERY_LIST` | `Q->i` | `Q->d`, `Q->L` | Returns the neighbors of a vertex. |
| `QUERY_EDGE` | None | `Q->i`, `Q->j` | Gives the next edge (or `-1, -1` if all were given). |
| `QUERY_NAME` | `Q->i` | `Q->name` | Gives the name of a vertex. |
| `QUERY_END` | None | None | Frees memory stored in `Q->data`. |

All the command-line parameters are in the substruct `Q->param` of the
`query` structure.

You can store local data in `Q->data` (this is required for `QUERY_EDGE`
to function). If `Q->data` contains a struct, it should probably be
called `struct optim` and initialized with the macro `INIT_OPTIM`
(`Q->data` was initially used only for optimizations). Look at existing
examples.

`free_query` contains `free(Q->data)` so it is unnecessary to add it in
`QUERY_END`. `Q->L` (set by `QUERY_LIST`) must be freed by the user.

The function should return 0 on success and 1 on failure, but
`QUERY_REINIT`, `QUERY_ADJ` and `QUERY_END` are considered to be always
successful, and other codes should either always fail or always succeed.

You can use `graphaux_rep` auxiliary function for graphs where all
vertices have a small degree. The macros `NEW_REP` and `REP_MATRIX` can
help. Look at existing examples.

### Declare the function

Add the name of your function in the right place in the file
`src/gengraph/graphs/graphs.h` (functions of the same file must be
together).

### Create the command

Open the file `src/gengraph-cli/args_graphs.c` and use the
`GRAPH_CONFIG` macro to create the command for your graph class, in the
function `ParseGraphArgs`. Before the function is a long comment
explaining what the arguments of `GRAPH_CONFIG` are.

## How to add a new operation?

The process is the same as for new graph classes. The prefix of files is
`op`, and functions should also have this prefix.

The parameter queries are stored in `Q->param.Q`. To read them, you must
use the wrapper API declared in `src/gengraph/query.h`: `QueryInit`,
`QueryAdj`, `QueryList`… Note that the `QueryList` and `QueryEdge`
functions never fail (they use `QueryAdj` as fallback). Functions of the
file `aux.c` are very helpful, especially `opaux` to init all parameter
queries. `QueryEnd` does not exist because the end is handled by
`free_query`.

The command must be added in the function `ParseOperationArgs`.
