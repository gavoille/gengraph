# À exécuter avec :
#   source tools/bash-completion.sh _build/tools/bash-completion _build/MANUAL.txt

complete -o default -C "$1 $2" "${3:-gengraph}"
