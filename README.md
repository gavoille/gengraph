# GenGraph — Graph Generator

A free/libre command-line program to generate graphs in plain text
and Graphviz’s [DOT](https://graphviz.org/doc/info/lang.html) format.
The latter gives the ability to get visual representations of graphs
in formats such as PDF, Xfig, SVG or PNG and others — cheers to the
Graphviz project. HTML output using [vis.js](http://visjs.org/) is
also available.

## Usage

```
gengraph [-html] [-help|?|-list|-version]
gengraph -help|? <word>
gengraph <graph>|-<option> [<parameter>]... ?
gengraph [<graph> [-<option> [<parameter>]...]...]...
```

The command parses the file MANUAL.txt to provide help.
An HTML-generated version is also available, built as
`gengraph.html` together with the binary.

*For the moment, help is in French only.*

You can quickly compile and run the project using the `gengraph.sh`
script:
```
./gengraph.sh ...
```

## Compile and install

```
make -j9
sudo make install
```

The `install` target will offer you the possibility to set the
installation directories.

Use the `uninstall` target to uninstall.

On macOS and other BSD-based systems, you may get better results
using `gmake` instead of `make`.

### Dependencies

- A POSIX-compliant environment
- A compiler supporting C11 and a few GNU extensions
  (e.g. GCC or Clang)
- GNU Make ≥ 4
- *(If compiling with glibc version < 2.36)* libbsd
- Graphviz *(optional)*

The `install` target requires GNU Bash or Zsh; you may have to
set the `SHELL` variable accordingly. Other targets	should work
with any POSIX shell.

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
./gengraph.sh debug <let’s experiment>...
DEBUGGER="lldb -o" ./gengraph.sh backtrace <what makes it crash>...
./gengraph.sh valgrind <triggering suspicious memory management>...
```

## Various tools

### Bash completion

A program is provided to get basic completion (graph names, as well
as first-level and second-level options) with Bash. This feature can
be enabled with the following command:
```
source tools/bash-completion.sh _build/ [gengraph]
```

`_build/` may be replaced with another folder name where the program
`tools/bash-completion` is located. It will search for `MANUAL.txt`
in its parent directory. The second parameter may be given to specify
which command the completion should be invoked for, `gengraph` being
the default.

There is no official procedure to install the feature (because it is
not mature enough). The correct folder to put it in would be
`$prefix/share/bash-completion` (subfolders: `completions` for the
script and `helpers` for the program).

### Working with a single source file

```
make merge
make split-all -j
```

The first command creates the file `gengraph.c` that gathers the contents
of all files within `src/`, and the manual and changelog files. This is
because the creator of GenGraph likes working with a lonely file.

The second command updates the files in `src/` according to changes in
`gengraph.c`; more exactly, it *overwrites* the files if their content
is different (the program does not check which is more recent).
It may create non-existing files and will ask before removing files.
Then it launches `make` to compile the program and the docs.

The alternative `split-debug` target launches `make debug`. Both
`split-all` and `split-debug` depend on the `split` target which can be
invoked independently.

The `gengraph.c` file is not meant at all to be compiled directly.
A program catches the output of compilers in order to show you the line
numbers of `gengraph.c` which are targeted by the messages.

### Checking the source code against the manual sections

The script `manual-vs-source.awk` is meant for that, but it is currently
obsolete. Previously, it could be used like this:
```
make merge
awk -f tools/manual-vs-source.awk gengraph.c
```

## Contributing

GenGraph is licensed under CeCILL-C, a French license with weak copyleft
(like the GNU LGPL). You are welcome to report bugs and submit merge
requests.

### Contributors

- Cyril Gavoille: creator of the project, Professor at LaBRI, University
  of Bordeaux
- Sylvain Chiron: as a student at the University of Bordeaux, did an
  internship with Cyril in spring 2023
