# GenGraph — Graph Generator

GenGraph is a free/libre command-line program to generate and process
graphs. Supported formats for graphs are plain text, Graphviz’s
[DOT](https://graphviz.org/doc/info/lang.html) (allowing export to PDF,
SVG, Xfig, PNG, etc.), and HTML using [vis.js](http://visjs.org/).
GenGraph is very lightweight and efficient. It may process graphs
without storing them in memory. It already offers many common or
specialized algorithms, and new ones are added regularly.

## Usage

```
gengraph [<graph>|-<option> [<parameter>]...]
```

The command parses the file MANUAL.txt to provide help. An
HTML-generated version is also available, built as `gengraph.html`
together with the binary.

*For the moment, help is in French only.*

You can quickly compile and run the project using the `gengraph` script
at the root of the repository:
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

To compile and run the GUI (once the dependencies are installed):
```
make gui -j9 USE_WX=1
_build/gengraph-gui
```

You can create a `Makefile.local` file to configure compilation,
containing some of the following lines:
- `USE_READLINE=1` to get GNU Readline features for the shell, if you
  have an enough recent version of it;
- `USE_WX=1` to use wxWidgets instead of POSIX for some features (useful
  if your system does not support POSIX, e.g. Windows).

### Dependencies

- A GNU-compatible C11 compiler, or a C23 compiler
- GNU Make
- *(On a POSIX environment without arc4random)* libbsd

Optionally:
- A POSIX-compliant environment
- GNU Readline
- Graphviz
- wxWidgets 3 and wxSVG

If you don’t want to use GNU Make, you can actually get a `gengraph2`
executable with a command such as:
```
cc -o gengraph2 -Isrc -Ilib/pcg-random/include -Ilib/handymacros -Ilib/clihe/include -DNDEBUG -O2 `find src lib -name \*.c` -lm
```

For the GUI, wxWidgets 3 and wxSVG are required.

### Supported platforms

GenGraph is regularly tested on:
- macOS latest (ARM64)
- GNU/Linux Manjaro (x86_64)
- Windows XP SP3 with [Cygwin](https://cygwin.org/) (x86)
- Windows 10 with [MSYS2](https://www.msys2.org/)/MinGW64 (x86_64)
- Android 15 with [Termux](https://termux.dev/) (ARM64)

On Windows with MSVC and Clang, you can get a working application with
this PowerShell command (after you have set `$env:path`, `$env:include`
and `$env:lib` as needed):
```
clang -o gengraph.exe -Isrc -Ilib\pcg-random\include -Ilib\handymacros -Ilib\clihe\include -DNDEBUG -O2 `
  -Wno-deprecated-declarations "-lclang_rt.builtins-x86_64" $(dir -Filter "*.c" -Recurse -Name | Select-String "^(lib|src)\\")
```

### Manual in PDF format

You can use the print functionality of your web browser. Note that the
HTML version of the manual has CSS rules dedicated to printing. There is
also a target:
```
make doc-pdf
```

It generates `gengraph_base.pdf` with Chromium, then `gengraph.pdf` with
Ghostscript to compress and title the document. You are advised to
create `gengraph_base.pdf` yourself to get access to more settings.

## Subprojects

This repository actually holds 3 subprojects:
- GenGraph Lib: a library of graph classes and graph algorithms;
- GenGraph Formats: a library of file formats for graphs;
- GenGraph CLI: the command-line interface to process graphs.

All subprojects depend on GenGraph Lib, and GenGraph CLI depends on all
other subprojects. Technically, GenGraph Lib and GenGraph Formats can be
used as libraries, without the command-line program, but more work has
to be done to remove the system of fatal errors and offer a more decent
API. Moreover, GenGraph Lib will probably be divided into more
subprojects (GenGraph Core, GenGraph Graphs and GenGraph Algos).

## Contributing

GenGraph is licensed under CeCILL-C, a French license with weak copyleft
(like the GNU LGPL). Thus you can work on your own copy of the
repository. Currently, the main project is internal to the University of
Bordeaux, so in order to report bugs and submit merge requests, you must
contact directly one of the contributors.

### Contributors

- Cyril Gavoille: creator of the project, Professor at LaBRI, University
  of Bordeaux
- Sylvain Chiron: formerly a student at the University of Bordeaux, did
  an internship with Cyril in spring 2023

#### Former contributors

- Raphaël Bourgouin, Adam Dammou, Arno Donias, Yahya Bel Hajjam, Sohayb
  El Yaktini : end-of-studies project at ENSEIRB, contributed to v6.5
