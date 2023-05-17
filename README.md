# Graph Generator

© Cyril Gavoille

A free/libre command-line program to generate graphs in many formats:
plain text, .dot, .pdf, .fig, .svg… Formats like .pdf or .fig
are produced thanks to GraphViz and allow visualization.

----

Petit programme libre en ligne de commande permettant de générer
des graphes dans plein de formats différents : texte, .dot, .pdf,
.fig, .svg… Certains formats (comme .pdf ou .jpg), produits
grâce à GraphViz, permettent de visualiser les graphes.

## Usage

```
gengraph [-options] graph [parameters]
```

The command parses the file MANUAL.txt to provide help.
An HTML-generated version is also available.

For the moment, help is in French only.

## Compile and install

```
make
sudo make install
```

The `install` target will offer you the possibility to set the
installation directories (pipe `yes` to skip in installation scripts).

Use the `uninstall` target to uninstall.
