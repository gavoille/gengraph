# GenGraph — Générateur de graphes

© Cyril Gavoille

Petit programme libre en ligne de commande permettant de générer
des graphes en texte brut ainsi qu’au format
[DOT](https://graphviz.org/doc/info/lang.html) de Graphviz.
Grâce à ce dernier, il est possible d’obtenir des représentations
des graphes aux formats PDF, Xfig, SVG, PNG et d’autres afin de
les visualiser. Un autre format proposé est celui de document HTML
utilisant [vis.js](http://visjs.org/).

## Utilisation

```
gengraph [-help|?|-list|-version]
gengraph -help|? <mot>
gengraph <graphe>|-<option> [<paramètre>]... ?
gengraph [<graphe> [-<option> [<paramètre>]...]...]...
```

La commande lit le fichier MANUAL.txt pour fournir de l’aide.
Un manuel au format HTML est également généré, sous le nom
`gengraph.html`, lors de la compilation.

*À l’heure actuelle, l’aide n’est disponible qu’en français.*

## Compilation et installation

```
make -j5
sudo make install
```

La cible `install` vous proposera de changer les dossiers de
destination de l’installation.

Utilisez la cible `uninstall` pour désinstaller le programme.

Sur macOS et les autres systèmes basés sur BSD, vous devrez
probablement utiliser `gmake` à la place de `make`.

### Dépendances

- Un environnement conforme au standard POSIX
- Un compilateur prenant en charge C11 et quelques extensions GNU
  (par ex. GCC ou Clang)
- GNU Make
- Graphviz *(optionnel)*
- *(Sur un environnement GNU avec glibc version < 2.36)* libbsd

Les cibles `install` et `uninstall` utilisent des fonctionnalités
de GNU Bash. Vous devrez peut-être fournir `SHELL=bash` à Make
en les invoquant.

### Plateformes

GenGraph a été testé sur :
- macOS Ventura avec [MacPorts](https://www.macports.org/) (ARM64)
- GNU/Linux Debian Buster et Manjaro (x86_64)
- Windows XP SP3 avec [Cygwin](https://cygwin.org/) (x86)
- Android 10 avec [Termux](https://termux.dev/) (ARM32)

## Débogage

```
make debug run ARGS="il est temps de faire une expérience"
make backtrace ARGS="ce qui fait planter" DEBUGGER="lldb -o"
```

## Autres outils

### Travailler avec un seul fichier source

```
make merge
make split all
```

La première commande crée le fichier `gengraph.c` par concaténation de
tous les fichiers du dossier `src/`, ainsi que du manuel et de
l’historique. Cela a été mis en place parce que le créateur de GenGraph
aime travailler avec un seul fichier.

La seconde ligne met à jour les fichiers de `src/` à partir de la
lecture de `gengraph.c` ; plus précisément, les fichiers dont le contenu
n’est pas strictement identique sont *écrasés* (le script ne cherche pas
à savoir quelle est la modification la plus récente). Puis le programme
et la documentation sont compilés.

Notez que le fichier `gengraph.c` n’est pas prévu pour être compilé
directement. Ainsi, les numéros de ligne donnés lors de la compilation
ne s’y rapportent pas (actuellement) : vous devez consulter les fichiers
du dossier `src/` (ou faire un calcul) pour savoir quelle ligne est visée.

### Comparer le code source avec les sections du manuel

Le script `manual-vs-source.awk` est prévu pour cela, mais il est
actuellement obsolète. Il pouvait être utilisé ainsi :
```
make merge
awk -f tools/manual-vs-source.awk gengraph.c
```

## Licence

Elle n’est pas encore choisie, mais il s’agira très certainement
d’une licence de logiciels libres au moins assez permissive.

## Contributeurs

- Cyril Gavoille : créateur du projet, Professeur au LaBRI, Université de Bordeaux
- Sylvain Chiron : étudiant à l’Université de Bordeaux, a fait un stage
  sous la tutelle de Cyril au printemps 2023
