# GenGraph — Graph Generator

A free/libre command-line program to generate and process graphs.
Supported formats for graphs are plain text and Graphviz’s
[DOT](https://graphviz.org/doc/info/lang.html). The latter gives the
ability to get visual representations of graphs in formats such as PDF,
Xfig, SVG or PNG and others — cheers to the Graphviz project. HTML
output using [vis.js](http://visjs.org/) is also available.

## Usage

```
gengraph [<graph>|-<option> [<parameter>]...]
```

The command parses the file MANUAL.txt to provide help.
An HTML-generated version is also available, built as
`gengraph.html` together with the binary.

*For the moment, help is in French only.*

You can quickly compile and run the project using the `gengraph`
script at the root of the repository:
```
./gengraph ...
```

## Compile and install

```
make -j9
sudo make install
```

The `install` target will offer you the possibility to set the
installation directories.

Use the `uninstall` target to uninstall.

On macOS and other BSD-based systems, you may get better results using
`gmake` instead of `make`.

### Dependencies

- A POSIX-compliant environment
- GCC or Clang, or a C23 compiler
- GNU Make ≥ 4
- *(If compiling with glibc version < 2.36)* libbsd
- Graphviz *(optional)*

GenGraph uses a few GNU C extensions, which became part of C23.

If you don’t want to use GNU Make, you can actually get the `gengraph`
executable with a command such as:
```
cc -o gengraph -I src `find src -name \*.c` -lm
```

### Target platforms

GenGraph has been compiled and tested on:
- macOS 13 (Ventura) with [MacPorts](https://www.macports.org/) (ARM64)
- GNU/Linux Debian 10 (Buster) (x86_64)
- GNU/Linux Manjaro (x86_64)
- Windows XP SP3 with [Cygwin](https://cygwin.org/) (x86)
- Android 10 with [Termux](https://termux.dev/) (ARM32)

## Debug

```
make debug -j9
./gengraph /debug <let’s experiment>...
./gengraph /backtrace <what makes it crash>...
./gengraph /valgrind <triggering suspicious memory management>...
```

### Testing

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

## Various tools

### Testing Bash completion

```
source tools/clih/bash-completion.sh _build/tools/clih/bash-completion _build/MANUAL.txt ./gengraph
```

The last parameter is the command for which completion will be enabled.

### Working with a single source file

```
make merge
make split-all -j
./gengraph /split <args>...
```

The first command creates the file `gengraph.c` that gathers the
contents of all files within `src/`, and the manual and changelog files.
This is because the creator of GenGraph is used to working with a lonely
file.

The second command updates the files in `src/` according to changes in
`gengraph.c`; more exactly, it *overwrites* the files if their content
is different (the program does not check which is more recent).
It may create non-existing files and will ask before removing files.
Then it launches `make` to compile the program and the docs.

The alternative `split-debug` target launches `make debug`. Both
`split-all` and `split-debug` depend on the `split` target which can be
invoked independently.

The third command is a trick to run `make split-all` then run GenGraph
with the given arguments. There is also `./gengraph /split-debug`.

The `gengraph.c` file is not meant to be compiled directly. A program
catches the output of compilers in order to show you the line numbers of
`gengraph.c` which are targeted by the messages.

### Getting the manual in PDF format

You can use the print functionality of your web browser. Note that the
HTML version of the manual has CSS rules dedicated to printing. There is
also a target:
```
make doc-pdf
```

It generates `gengraph_base.pdf` with Chromium, then `gengraph.pdf` with
Ghostscript to compress and title the document. You are advised to
create `gengraph_base.pdf` yourself to get access to more settings.

## Contributing

GenGraph is licensed under CeCILL-C, a French license with weak copyleft
(like the GNU LGPL). Thus you can work on your own copy of the
repository. Currently, the main project is internal to the University of
Bordeaux, so in order to report bugs and submit merge requests, you must
contact directly one of the contributors.

### Contributors

- Cyril Gavoille: creator of the project, Professor at LaBRI, University
  of Bordeaux
- Sylvain Chiron: as a student at the University of Bordeaux, did an
  internship with Cyril in spring 2023
