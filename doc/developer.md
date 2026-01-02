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
    RET_a(0);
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
functions never fail (they use `QueryList` and `QueryAdj` as fallback).
Functions of the file `aux.c` are very helpful, especially `opaux` to
init all parameter queries. `QueryEnd` does not exist because the end is
handled by `free_query`.

The command must be added in the function `ParseOperationArgs`.

## How to run GenGraph with a debugger or Valgrind?

You can run any of these commands:
```
make debug -j9 && lldb _build/debug/gengraph <some situation>...
./gengraph /debug <let’s experiment>...
./gengraph /valgrind <triggering suspicious memory management>...
```

## How to run and use tests?

```
make test -j9
```
Look at segfaults, failed assertions and other errors in the output.

To get a backtrace, you have to ignore errors to keep the executable,
then use the debugger:
```
make test -j9 -i
lldb _build/test/...
run
bt
```

You can also check for memory leaks if Valgrind is installed on your
system:
```
make clean-test
make test -j9 PROFILER="valgrind -q"
```

## How to test Bash completion?

```
source tools/clih/bash-completion.sh _build/tools/clih/bash-completion _build/MANUAL.txt ./gengraph
```

The last argument (`./gengraph` above) is the command for which completion will be enabled.

## How to work with a single source file?

This is a quite obsolete feature but probably still works. GenGraph was
initially entirely coded in a single C source file called `gengraph.c`,
containing up to 26,000 lines of code (including the manual). Then, a
new contributor split this file into more than 100 source files. The
creator of GenGraph couldn’t directly adopt this new organization, so a
transitional system was developed to help him.

It works with the following commands:
```
make merge
make split-all -j
./gengraph /split <args>...
```

The first command creates the file `gengraph.c` that gathers the
contents of all files within `src/`, and the manual and changelog files.

The second command updates the files in `src/` according to changes in
`gengraph.c`; more exactly, it *overwrites* the files if their content
is different (the program does not check which is more recent).
It may create non-existing files and will ask before removing files.
Then it launches `make` to compile the program and the docs, applying a
filter on the output to add the line numbers of `gengraph.c` along with
the compiler’s messages.

The alternative `split-debug` target launches `make debug`. Both
`split-all` and `split-debug` depend on the `split` target which can be
invoked independently.

The third command is a shortcut to run `make split-all`, then run
GenGraph with the given arguments. There is also `./gengraph
/split-debug`.
