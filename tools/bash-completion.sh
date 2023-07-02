# À sourcer avec :
#   source tools/bash-completion.sh _build

complete -o default -C `realpath "$1"/tools/bash-completion` "${2:-gengraph}"
