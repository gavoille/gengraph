# GenGraph — Générateur de graphes

Programme libre en ligne de commande permettant de générer
des graphes en texte brut ainsi qu’au format
[DOT](https://graphviz.org/doc/info/lang.html) de Graphviz.
Grâce à ce dernier, il est possible d’obtenir des représentations
des graphes aux formats PDF, Xfig, SVG, PNG et d’autres afin de
les visualiser. Un autre format proposé est celui de document HTML
utilisant [vis.js](http://visjs.org/).

## Utilisation

```
gengraph [-html] [-help|?|-list|-version]
gengraph -help|? <mot>
gengraph <graphe>|-<option> [<paramètre>]... ?
gengraph [<graphe> [-<option> [<paramètre>]...]...]...
```

La commande lit le fichier MANUAL.txt pour fournir de l’aide.
Un manuel au format HTML est également généré, sous le nom
`gengraph.html`, lors de la compilation.

*À l’heure actuelle, l’aide n’est disponible qu’en français.*

Le projet peut être rapidement compilé et exécuté à l’aide du
script `gengraph.sh` :
```
./gengraph.sh ...
```

## Compilation et installation

```
make -j9
sudo make install
```

La cible `install` vous proposera de changer les dossiers de
destination de l’installation.

La cible `uninstall` permet de désinstaller le programme.

Sur macOS et les autres systèmes basés sur BSD, vous obtiendrez
peut-être de meilleurs résultats en utilisant `gmake` plutôt que
`make`.

### Dépendances

- Un environnement conforme au standard POSIX
- Un compilateur prenant en charge C11 et quelques extensions GNU
  (par ex. GCC ou Clang)
- GNU Make ≥ 4
- *(Sur un environnement GNU avec glibc version < 2.36)* libbsd
- Graphviz *(optionnel)*

La cible `install` requiert GNU Bash ou bien Zsh ; définissez
éventuellement la valeur de la variable `SHELL`. Les autres
cibles sont censées fonctionner avec n’importe quel interpréteur
de commandes POSIX.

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
./gengraph.sh debug <il est temps de faire une expérience>...
DEBUGGER="lldb -o" ./gengraph.sh backtrace <ce qui fait planter>...
./gengraph.sh valgrind <test d’une gestion suspecte de la mémoire>...
```

## Autres outils

### Complétion pour Bash

Un programme est fourni pour avoir une complétion basique (noms de
graphes, options de premier niveau et de deuxième niveau) avec Bash.
Cette complétion peut être activée avec la commande suivante :
```
source tools/bash-completion.sh _build/ [gengraph]
```

`_build/` peut être remplacé par un autre nom de dossier où trouver le
programme `tools/bash-completion`. Celui-ci cherchera le fichier
`MANUAL.txt` dans son dossier parent. Le deuxième paramètre,
facultatif, est le nom de la commande pour laquelle cette complétion
doit être invoquée, par défaut `gengraph`.

Il n’y a pas de procédure officielle pour installer la fonctionnalité
(parce qu’elle n’est pas mature). Le bon dossier où la placer serait
`$prefix/share/bash-completion` (sous-dossiers `completions` pour le
script et `helpers` pour le programme).

### Travailler avec un seul fichier source

```
make merge
make split-all -j
```

La première commande crée le fichier `gengraph.c` par concaténation de
tous les fichiers du dossier `src/`, ainsi que du manuel et de
l’historique. Cela a été mis en place parce que le créateur de GenGraph
aime travailler avec un seul fichier.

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

Le fichier `gengraph.c` n’est absolument pas prévu pour être compilé
directement. La sortie des compilateurs est filtrée par un programme qui
y ajoute les numéros de ligne de `gengraph.c` visés par les messages.

### Comparer le code source avec les sections du manuel

Le script `manual-vs-source.awk` est prévu pour cela, mais il est
actuellement obsolète. Il pouvait être utilisé ainsi :
```
make merge
awk -f tools/manual-vs-source.awk gengraph.c
```

## Contributions

GenGraph est sous licence CeCILL-C, une licence française à gauche
d'auteur faible (tout comme la GNU LGPL). Les rapports de bogue et
demandes de fusion sont les bienvenus.

### Contributeurs

- Cyril Gavoille : créateur du projet, Professeur au LaBRI, Université de
  Bordeaux
- Sylvain Chiron : étudiant à l’Université de Bordeaux, a fait un stage
  sous la tutelle de Cyril au printemps 2023
