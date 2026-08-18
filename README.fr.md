# GenGraph — Générateur de graphes

GenGraph est un programme libre en ligne de commande permettant de
générer et traiter des graphes. Les graphes peuvent être remis en texte
brut, au format [DOT](https://graphviz.org/doc/info/lang.html) de
Graphviz (permettant l’export en PDF, SVG, Xfig, PNG, etc.), et HTML
utilisant [vis.js](http://visjs.org/). GenGraph est très léger et
efficace. Il peut souvent traiter les graphes sans les stocker en
mémoire. Il propose déjà de nombreux algorithmes communs ou spécialisés,
et de nouveaux sont ajoutés régulièrement.

## Usage

```
gengraph [<graphe>|-<option> [<paramètre>]...]...
```

La commande lit le fichier MANUAL.txt pour fournir de l’aide. Un manuel
au format HTML est également généré, sous le nom `gengraph.html`, lors
de la compilation.

*À l’heure actuelle, l’aide n’est disponible qu’en français.*

Le projet peut être rapidement compilé et exécuté à l’aide du script
`gengraph` situé à la racine du dépôt :
```
./gengraph ...
```

## Compilation et installation

```
make -j9
sudo make install
```

La cible `install` vous proposera de changer les dossiers de destination
de l’installation.

La cible `uninstall` permet de désinstaller le programme.

Sur macOS et les systèmes basés sur BSD, vous obtiendrez peut-être de
meilleurs résultats en utilisant `gmake` plutôt que `make`.

Pour compiler et exécuter l'interface graphique (une fois les
dépendances installées) :
```
make gui -j9
_build/tools/gui
```

### Dépendances

- Un compilateur GNU C11, ou un compilateur C23
- GNU Make ≥ 4
- *(Sur un environnement GNU avec glibc version < 2.36)* libbsd
- Un environnement conforme au standard POSIX *(optionnel)*
- Graphviz *(optionnel)*

Si vous préférez ne pas utiliser GNU Make, vous pouvez en fait obtenir
un exécutable `gengraph2` avec une commande telle que :
```
cc -o gengraph2 -Isrc -Ilib/pcg-random/include -Ilib/handymacros -Ilib/clih/include -DNDEBUG -O2 `find src lib -name \*.c` -lm
```

Pour l'interface graphique, wxWidgets 3 et wxSVG sont requis.

### Systèmes pris en charge

GenGraph a été testé avec succès sur :
- macOS 13 (Ventura) avec [MacPorts](https://www.macports.org/) (ARM64)
- GNU/Linux Debian 12 (Bookworm) (x86_64)
- GNU/Linux Manjaro (x86_64)
- Windows XP SP3 avec [Cygwin](https://cygwin.org/) (x86)
- Android 11 avec [Termux](https://termux.dev/) (ARM64)

## Manuel au format PDF

Utilisez la fonctionnalité d’impression de votre navigateur. La version
HTML du manuel a des règles de style spécifiques pour l’impression. Il y
a également une cible :
```
make doc-pdf
```

Cela génère `gengraph_base.pdf` avec Chromium, puis `gengraph.pdf` avec
Ghostscript pour compresser et intituler le document. Il est conseillé
de créer `gengraph_base.pdf` par soi-même afin de pouvoir le configurer.

## Sous-projets

Ce dépôt abrite en fait 4 sous-projets :
- GenGraph Lib : une bibliothèque de classes et d’algorithmes de
  graphes ;
- GenGraph Formats : une bibliothèque de formats de fichiers pour les
  graphes ;
- GenGraph CLI : l’interface en ligne de commande pour traiter des
  graphes ;
- Clih (command-line interface help) : une petite bibliothèque pour les
  fonctionnalités d’aide.

Actuellement, Clih est indépendant, mais les 3 autres sous-projets
dépendent de tous les autres. Il reste du travail à faire pour diviser
GenGraph Lib en plus de sous-projets (GenGraph Core, GenGraph Graphs et
GenGraph Algos), obtenir un bon graphe de dépendances et offrir une API
plus décente.

## Contributions

GenGraph est sous licence CeCILL-C, une licence française à gauche
d'auteur faible (tout comme la GNU LGPL). Vous pouvez donc travailler
sur votre propre copie du dépôt. Actuellement, le projet principal est
interne à l’Université de Bordeaux ; afin de rapporter des bogues et
soumettre des demandes de fusion, vous devez donc contacter directement
un des contributeurs.

### Contributeurs

- Cyril Gavoille : créateur du projet, Professeur au LaBRI, Université de
  Bordeaux
- Sylvain Chiron : étudiant à l’Université de Bordeaux, a fait un stage
  sous la tutelle de Cyril au printemps 2023
