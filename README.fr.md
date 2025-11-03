# GenGraph — Générateur de graphes

Programme libre en ligne de commande permettant de générer et traiter
des graphes. Les graphes peuvent être remis en texte brut ainsi qu’au
format [DOT](https://graphviz.org/doc/info/lang.html) de Graphviz. Grâce
à ce dernier, il est possible d’obtenir des représentations des graphes
aux formats PDF, Xfig, SVG, PNG et d’autres afin de les visualiser. Un
autre format proposé est celui de document HTML utilisant
[vis.js](http://visjs.org/).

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

Sur macOS et les autres systèmes basés sur BSD, vous obtiendrez
peut-être de meilleurs résultats en utilisant `gmake` plutôt que `make`.

### Dépendances

- Un environnement conforme au standard POSIX
- GCC ou Clang, ou un compilateur prenant en charge C23
- GNU Make ≥ 4
- *(Sur un environnement GNU avec glibc version < 2.36)* libbsd
- Graphviz *(optionnel)*

GenGraph utilise quelques extensions GNU du C, standardisées dans C23.

Si vraiment vous ne voulez pas utiliser GNU Make, vous pouvez obtenir
l’exécutable `gengraph` avec une commande telle que :
```
cc -o gengraph -I src `find src -name \*.c` -lm
```

### Plateformes

GenGraph a été testé sur :
- macOS 13 (Ventura) avec [MacPorts](https://www.macports.org/) (ARM64)
- GNU/Linux Debian 10 (Buster) (x86_64)
- GNU/Linux Manjaro (x86_64)
- Windows XP SP3 avec [Cygwin](https://cygwin.org/) (x86)
- Android 10 avec [Termux](https://termux.dev/) (ARM32)

## Débogage

```
make debug -j9
./gengraph /debug <il est temps de faire une expérience>...
./gengraph /backtrace <ce qui fait planter>...
./gengraph /valgrind <test d’une gestion suspecte de la mémoire>...
```

### Tests

```
make test -j9
```
Cherchez s’il y a des erreurs de segmentation, des assertions manquées ou
d’autres erreurs dans la sortie.

Pour obtenir une trace des appels, il faut ignorer les erreurs afin de
garder l’exécutable, puis utiliser le débogueur :
```
make test -j9 -i
lldb _build/test/...
run
bt
```

## Autres outils

### Tester la complétion pour Bash

```
source tools/clih/bash-completion.sh _build/tools/clih/bash-completion _build/MANUAL.txt ./gengraph
```

Le dernier paramètre est le nom de la commande pour laquelle la
complétion doit être invoquée.

### Travailler avec un seul fichier source

```
make merge
make split-all -j
./gengraph /split <args>...
```

La première commande crée le fichier `gengraph.c` par concaténation de
tous les fichiers du dossier `src/`, ainsi que du manuel et de
l’historique. Cela a été mis en place parce que le créateur de GenGraph
a l’habitude de travailler avec un seul fichier.

La seconde commande met à jour les fichiers de `src/` à partir de la
lecture de `gengraph.c` ; plus précisément, les fichiers dont le contenu
n’est pas strictement identique sont *écrasés* (le programme ne cherche
pas à savoir quelle est la modification la plus récente). Elle peut
créer de nouveaux fichiers, et demandera confirmation avant d’effacer un
fichier. Puis `make` est lancé pour compiler le programme et la
documentation.

La cible alternative `split-debug` lance `make debug`. Les cibles
`split-all` et `split-debug` dépendent toutes les deux de la cible
`split` qui peut en fait être invoquée indépendamment.

La troisième commande est un raccourci pour exécuter `make split-all`
puis lancer GenGraph avec les arguments fournis. Il y a également
`./gengraph /split-debug`.

Le fichier `gengraph.c` n’est pas prévu pour être compilé directement.
La sortie des compilateurs est filtrée par un programme qui y ajoute les
numéros de ligne de `gengraph.c` visés par les messages.

### Obtenir le manuel au format PDF

Utilisez la fonctionnalité d’impression de votre navigateur. La version
HTML du manuel a des règles de style spécifiques pour l’impression. Il y
a également une cible :
```
make doc-pdf
```

Cela génère `gengraph_base.pdf` avec Chromium, puis `gengraph.pdf` avec
Ghostscript pour compresser et intituler le document. Il est conseillé
de créer `gengraph_base.pdf` par soi-même afin de pouvoir le configurer.

## Contributions

GenGraph est sous licence CeCILL-C, une licence française à gauche
d'auteur faible (tout comme la GNU LGPL). Vous pouvez donc travailler sur
votre propre copie du dépôt. Actuellement, le projet principal est
interne à l’Université de Bordeaux ; afin de rapporter des bogues et
soumettre des demandes de fusion, vous devez donc contacter directement
un des contributeurs.

### Contributeurs

- Cyril Gavoille : créateur du projet, Professeur au LaBRI, Université de
  Bordeaux
- Sylvain Chiron : étudiant à l’Université de Bordeaux, a fait un stage
  sous la tutelle de Cyril au printemps 2023
