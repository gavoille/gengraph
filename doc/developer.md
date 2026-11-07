# GenGraph developer manual

## How to read the graph of a query?

One way is to store it in memory: use `GenQueryGraph(Q)` to get the
graph of `Q` in a structure. Call this graph `G`, then:
- `G->n` is the order;
- `G->d[v]` is the degree of vertex `v`;
- `G->L[v][a]` is `v`'s `a`-th neighbor;
- `G->sym` is `true` for an undirected graph.

The preferred way is to avoid storing graphs in memory and use the
following functions:
- `QueryInit(Q)`, must be called first to initialize the query (if the
  query is already initialized, it calls `QueryReinit(Q, NULL)`);
- `QueryReinit(Q, &qe_data)` can be used to restart edge browsing or
  free the memory used within `qe_data` (either argument may be `NULL`);
- `QueryAdjOrdered(Q, i, j)` gives the number of edges from `i` to `j`;
- if `Q->directed` is `true` or you know that `i < j`, then you can use
  `QueryAdj(Q, i, j)` directly for better performance;
- `QueryList(Q, i)` fills `Q->d` and `Q->L` with the degree and the list
  of neighbors of `i` (must be followed by `free(Q->L)`);
- `QueryEdge(Q, &qe_data)` assigns the next edge to `Q->i` and `Q->j`,
  and returns `false` when all edges were passed;
- `QueryName(Q, i)` gives the name of a vertex (stored in `Q->name`).

The order (number of vertices) of the graph is stored in `Q->n` after
the call `QueryInit(Q)`. Initialization may also determine the positions
of vertices, stored in `Q->xy->pos`. `Q->directed` tells if the graph is
directed or not.

Browsing the edges must be done like this:
```c
query_edge_data qe_data = {};
while (QueryEdge(Q, &qe_data)) {
  // Use Q->i and Q->j
}
QueryReinit(Q, &qe_data); // Not necessary if you reached the end of the list of edges
```

`Q->fast` gives a hint about how the user wants you to browse the
graph, but it's not mandatory to follow it. If you want to support
several modes:
- if `Q->fast` is `false`: you should browse with `QueryAdj`;
- if `Q->fast` is `true`: you should browse with `QueryEdge`, or
  `QueryList` if it's better for you.

All GenGraph graph classes provide adjacency matrix access, so a
`QueryAdj` call quickly calls the function of the graph class. However,
`QueryList` may be emulated with `QueryAdj` if the graph class does not
provide adjacency list browsing, and `QueryEdge` may be emulated with
`QueryList` or even `QueryAdj`. Emulations add much overhead, but are a
good simple solution.

If your need is just to print a graph to standard output, use
`Output("-", Q, false)` or `PrintGraph(G)` from GenGraph Formats.

## How to add a new graph class?

For a base graph, there are three files to edit. If your graph is a
compound graph (i.e. an existing graph with specific arguments), you
can jump directly to step 3: create the command.

### Create your graph function

Choose a file in the folder `src/gengraph/graphs/` where you graph
function should go. It must have the right prefix: `undir` or
`directed`. The files `undir.c` and `directed.c` can gather small graph
functions. Note that there is also `fixed.c` for constant graphs using a
specific API. If you create a new file, include `common.h` in it.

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
| `QUERY_EDGE` | None | `Q->i`, `Q->j` | Gives the next edge, or `-1, -1` if all were given. |
| `QUERY_NAME` | `Q->i` | `Q->name` | Gives the name of a vertex. |
| `QUERY_END` | None | None | Frees memory stored in `Q->data`. |

All the command-line parameters are in the substruct `Q->param` of the
`query` structure.

You can store local data in `Q->data` (note that this is required for
`QUERY_EDGE` to function). If `Q->data` contains a struct, it should
probably be called `struct optim` and initialized with the macro
`INIT_OPTIM` (`Q->data` was initially used only for optimizations). Look
at existing examples.

`free_query` contains `free(Q->data)` so it is unnecessary to add it in
`QUERY_END` (if it must not be freed by `free`, it must be `NULL`).
`Q->L` (set by `QUERY_LIST`) must be freed by the user.

The function should return 0 on success and 1 on failure, but
`QUERY_REINIT`, `QUERY_ADJ` and `QUERY_END` are considered to be always
successful, and other codes should either always fail or always succeed.

You can use `graphaux_rep` auxiliary function for graphs where all
vertices have a small out-degree (a _k_-orientation). The macros
`NEW_REP` and `REP_MATRIX` can help. Look at existing examples.

### Declare the function

Add the name of your function in the right place in the file
`src/gengraph/graphs/graphs.h`. Functions of the same file should be
together.

### Create the command

Open, in the folder `src/gengraph-cli/command`:
- either the file `base_graphs.c` for a base graph;
- or the file `compound_graphs.c` for a compound graph;
- or the file `ops.c` for an operation (see below).

Inside the file, use the `QUERY_CONFIG` macro to create the
configuration for creating a query for your graph class, in the big
array (`BASE_GRAPHS`, etc.). The first argument is the list of words
that can be used on the command line to invoke the graph, the second one
is the function. Then, you can give as many arguments as you like to
change the query's content, using the Command API (see below).

### Test and document

After manual testing, for the stability of your feature, you might want
to put a test for your graph in the folder `test/graphs` or `test/ops`.

Do not forget to document your graph in `MANUAL.txt`, and tell you have
just added it in `CHANGELOG.txt`.

## How to add a new operation?

The process is the same as for new graph classes. The prefix of files is
`op_`, and functions should also have this prefix.

The parameter queries are stored in `Q->param.Q`. To read them, you must
use the wrapper API presented above. Functions of the file `aux.c` are
very helpful, especially `opaux` to init all parameter queries (look at
existing usages). `QueryEnd` does not exist because the end is handled
by `free_query`.

The command must be added in the file `src/gengraph-cli/command/ops.c`,
in the `OPS` array.

## How to use the Command API?

The Command API is a module of GenGraph CLI used to describe the
parameters of commands. It is currently used for queries (graphs and
operations), algorithms (`-check` and `-test`) and positioning features.
The API offers a normalized set of parameters that can be used by the
various commands, e.g. an integer, a string, an array of queries, a
selector of integers, a list of parameters, etc.

Thanks to the description of your command (done with macros), in the
`command_config` structure, the module will get the required values for
the command when it is invoked. It can get them with several ways:
either randomly or from command line. If you define new parameter
functions, you have to manage these two ways. With the values, it fills
a `command_data` structure, which will be converted to the correct
structure (with the help of a simple specialized function): `query`,
`check_info`, `qtest_t`, etc.

The module and the various modules which use it are in the folder
`src/gengraph-cli/command`. In `command.h`, you have the various macros
that you can use with comments explaining what they do. Look at existing
examples (or at their code) to understand how to use them. For instance,
the parameter `CP_CONST_INTS(4, 5, 6)` will add 3 const integers to
`->param.i` (so this does not depend of the way of getting values). “CP”
is for “command parameter”.

The `COMMAND_CONFIG` is the main macro to which you give the others. The
first argument is the list of words that can be used to invoke the
command on the command line, then you give a list of *sequential
instructions* which will be run to construct the command data. Usually,
the user modules have their own macro to force to give a second
argument, e.g. `QUERY_CONFIG` requires the function of the query (under
the hood, it uses the macro `CP_QUERY_METHODS`).

If the existing macros/functions are not enough for your case of
command, you have 4 possibilities.

### Modify an int with a function

If you simply need to modify an integer with a function on itself, you
can define such a function (takes an `int`, returns an `int`) and use
the macro `CP_INT_MODIFY(indexInParamI, func)`.

### Add a checker and a generator

If your needs are correlated with the check of a value and/or the way to
generate it randomly, you can define a checker and/or a generator. A
checker must return false if the value received from command line is not
valid. It can also modify the query, but should probably avoid
(de)allocating values. Give the correct size to your arrays by
populating them with constants before the checker assigns the correct
values instead. It must not read anything on the command line.

There are predefined checker/generator pairs, with macros to use them
(prefix: `CC_` for “command checker”).

### Add a function which arbitrarily modifies the command data

With the macro `COMMAND_MODIFY`, you can ask that a function is called
to modify the command data. Just like the checker, it should probably
neither allocate nor deallocate things in the command data, and must not
read anything on the command line.

### Add a new command parameter reader

If you need to read new special things from a command line, a solution
is to read strings (`CP_STRING`) and use `COMMAND_MODIFY`.

The cleaner (especially if you need to use it many times), but more
complicated solution, is to add a new command parameter reader.

1. In `command.h`:
   - Add an element for your reader in the enumeration of `CPARAM_*`.
   - In the structure `command_param`, if needed, add a substruct (in
     the union) containing the parameters of your reader.
   - Add a `CP_*` macro to provide easily the necessary arguments to
     your reader.
2. In `command.c`:
   - Create two functions ending with `CL` and `AG` to handle the
     command-line and auto-generated parameterization.
   - Add them in the two arrays `applyParamsCL` and `applyParamsAG`.

Then, you can use the macro you created.

## How to run GenGraph with a debugger or Valgrind?

You can run any of these commands:
```
make debug -j9 && lldb _build/debug/gengraph
./gengraph /debug <let's experiment>...
./gengraph /valgrind <triggering suspicious memory management>...
```

The `/debug` mode of the `gengraph` script just runs the debug version
of GenGraph: the `NDEBUG` macro is not defined, so `assert` checks are
done and the statements within `DEBUG(...)` are run.

## How to run and use tests?

```
make test -j9
```
Look at segfaults, failed assertions and other errors in the output.

To get a backtrace, you can use the debugger on a specific test file:
```
lldb _build/test/...
run
bt
```

You can also check for memory errors and leaks if Valgrind is installed
on your system:
```
make test -j9 VALGRIND=1
```

## How to test Bash completion?

```
source tools/clihe/bash-completion.sh _build/tools/clihe/bash-completion _build/MANUAL.txt ./gengraph
```

The last argument (`./gengraph` above) is the command for which
completion will be enabled.

## How to work with a single source file?

This is a quite obsolete feature but probably still works. GenGraph was
initially entirely coded in a single C source file called `gengraph.c`,
containing up to 26,000 lines of code (including the manual). Then, a
new contributor split this file into more than 100 source files. The
creator of GenGraph couldn't directly adopt this new organization, so a
transitional system was developed to help him.

It works with the following commands:
```
make merge
make split-all -j9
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
the compiler's messages.

The alternative `split-debug` target launches `make debug`. Both
`split-all` and `split-debug` depend on the `split` target which can be
invoked independently.

The third command is a shortcut to run `make split-all`, then run
GenGraph with the given arguments. There is also `./gengraph
/split-debug`.
