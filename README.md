# GenGraph — Graph Generator

© Cyril Gavoille

A free/libre command-line program to generate graphs in plain text
and Graphviz’s [DOT](https://graphviz.org/doc/info/lang.html) format.
The latter gives the ability to get visual representations of graphs
in formats such as PDF, Xfig, SVG or PNG and others — cheers to the
Graphviz project. HTML output using [vis.js](http://visjs.org/) is
also available.

## Usage

```
gengraph [-help|?|-list|-version]
gengraph -help|? <word>
gengraph <graph>|-<option> [<parameter>]... ?
gengraph [<graph> [-<option> [<parameter>]...]...]...
```

The command parses the file MANUAL.txt to provide help.
An HTML-generated version is also available, built as
`gengraph.html` together with the binary.

*For the moment, help is in French only.*

## Compile and install

```
make -j5
sudo make install
```

The `install` target will offer you the possibility to set the
installation directories.

Use the `uninstall` target to uninstall.

On macOS and other BSD-based systems, you will probably have to use
`gmake` instead of `make`.

### Dependencies

- A POSIX-compliant environment
- A compiler supporting C11 and GNU extensions (e.g. GCC or Clang)
- GNU Make
- Graphviz *(optional)*
- *(If compiling with glibc version < 2.36)* libbsd

The `install` and `uninstall` targets use features of GNU Bash.
You may need to give `SHELL=bash` to Make when invoking them.

### Target platforms

GenGraph has been compiled and tested on:
- macOS Ventura with [MacPorts](https://www.macports.org/) (ARM64)
- GNU/Linux Debian Buster and Manjaro (x86_64)
- Windows XP SP3 with [Cygwin](https://cygwin.org/) (x86)
- Android 10 with [Termux](https://termux.dev/) (ARM32)

## Debug

```
make debug run ARGS="let’s experiment"
make backtrace ARGS="what makes it crash" DEBUGGER="lldb -o"
```

## Various tools

### Working with a single source file

```
make merge
make split all
```

The first command creates the file `gengraph.c` that gathers the contents
of all files within `src/`, and the manual and changelog files. This is
because the creator of GenGraph likes working with a single lonely file.

The second command updates the files in `src/` according to changes in
`gengraph.c`; more exactly, it *overwrites* the files if their content
is different (the script does not check which is more recent).
Then it compiles the program and the docs.

Note that this `gengraph.c` file is not meant at all to be compiled
directly. Hence for compiler messages, you (currently) still need to
check the files in `src/` to have the right line number (or you must
calculate the equivalent).

### Checking the source code against the manual sections

The script `manual-vs-source.awk` is meant for that, but it is currently
obsolete. Previously, it could be used like this:
```
make merge
awk -f tools/manual-vs-source.awk gengraph.c
```

## License

It has to be chosen, but it will be a rather permissive libre software
license.

## Contributors

- Cyril Gavoille: creator of the project, Professor at the University of Bordeaux
- Sylvain Chiron: student at the University of Bordeaux, did an internship
  with Cyril in spring 2023
