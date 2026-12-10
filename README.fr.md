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

Pour compiler et exécuter l'interface graphique (une fois les
dépendances installées) :
```
make gui -j9 USE_WX=1
_build/gengraph-gui
```

Vous pouvez créer un fichier `Makefile.local` pour configurer la
compilation, en y mettant des lignes parmi les suivantes :
- `USE_READLINE=1` pour avoir les fonctionnalités de GNU Readline pour
  le shell, si votre version de Readline est assez récente ;
- `USE_WX=1` pour utiliser wxWidgets plutôt que POSIX pour certaines
  fonctionnalités (utile si votre système ne prend pas en charge POSIX,
  par exemple Windows).

### Dépendances

- Un compilateur C11 compatible GNU, ou un compilateur C23
- GNU Make
- *(Sur un environnement POSIX sans arc4random)* libbsd

Facultativement :
- Un environnement conforme au standard POSIX
- GNU Readline
- Graphviz
- wxWidgets 3 et wxSVG

Si vous préférez ne pas utiliser GNU Make, vous pouvez en fait obtenir
un exécutable `gengraph2` avec une commande telle que :
```
cc -o gengraph2 -Isrc -Ilib/pcg-random/include -Ilib/handymacros -Ilib/clihe/include -DNDEBUG -O2 `find src lib -name \*.c` -lm
```

Pour l'interface graphique, wxWidgets 3 et wxSVG sont requis.

### Systèmes pris en charge

GenGraph est testé sur :
- macOS à jour (ARM64)
- GNU/Linux Manjaro (x86_64)
- Windows XP SP3 avec [Cygwin](https://cygwin.org/) (x86)
- Windows 10 avec [MSYS2](https://www.msys2.org/)/MinGW64 (x86_64)
- Android 15 avec [Termux](https://termux.dev/) (ARM64)

Sous Windows, avec MSVC et Clang, vous pouvez obtenir une application
fonctionnelle avec cette commande PowerShell (après avoir paramétré
`$env:path`, `$env:include` et `$env:lib` comme il faut) :
```
clang -o gengraph.exe -Isrc -Ilib\pcg-random\include -Ilib\handymacros -Ilib\clihe\include -DNDEBUG -O2 `
  -Wno-deprecated-declarations "-lclang_rt.builtins-x86_64" $(dir -Filter "*.c" -Recurse -Name | Select-String "^(lib|src)\\")
```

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

Ce dépôt abrite en fait 3 sous-projets :
- GenGraph Lib : une bibliothèque de classes et d’algorithmes de
  graphes ;
- GenGraph Formats : une bibliothèque de formats de fichiers pour les
  graphes ;
- GenGraph CLI : l’interface en ligne de commande pour traiter des
  graphes.

Tous les sous-projets dépendent de GenGraph Lib, et GenGraph CLI dépend
de tous les autres sous-projets. Techniquement, GenGraph Lib et GenGraph
Formats peuvent être utilisés comme des bibliothèques, sans le programme
en ligne de commande, mais du travail reste à faire pour éliminer le
système d’erreurs fatales et offrir une API plus décente. De plus,
GenGraph Lib sera probablement subdivisé en plus de sous-projets
(GenGraph Core, GenGraph Graphs et GenGraph Algos).

## Contributions

GenGraph est sous licence CeCILL-C, une licence française à gauche
d'auteur faible (tout comme la GNU LGPL). Vous pouvez donc travailler
sur votre propre copie du dépôt. Actuellement, le projet principal est
interne à l’Université de Bordeaux ; afin de rapporter des bogues et
soumettre des demandes de fusion, vous devez donc contacter directement
un des contributeurs.

### Contributeurs

- Cyril Gavoille : créateur du projet, Professeur au LaBRI, Université
  de Bordeaux
- Sylvain Chiron : ancien étudiant à l’Université de Bordeaux, a fait un
  stage sous la tutelle de Cyril au printemps 2023

#### Contributeurs passés

- Raphaël Bourgouin, Adam Dammou, Arno Donias, Yahya Bel Hajjam, Sohayb
  El Yaktini : projet de fin d’études à l’ENSEIRB, ont contribué à la
  v6.5
