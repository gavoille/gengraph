# À exécuter avec :
#   source tools/bash-completion.sh _build/tools/bash-completion _build/MANUAL.txt

GENGRAPH_COMPLETION_HELPER="$1 $2"

gengraph_completion() {
  export COMP_LINE COMP_POINT
  readarray -t COMPREPLY < <($GENGRAPH_COMPLETION_HELPER)
  if [[ "${COMPREPLY[0]::2}" = "- " ]]; then
    curArgBeg=${COMPREPLY[0]:2}
    unset COMPREPLY[0]
    readarray -t COMPREPLY -O ${#COMPREPLY[@]} < <(compgen -o default "$curArgBeg")
  fi
}

complete -o filenames -o bashdefault -F gengraph_completion "${3:-gengraph}"
