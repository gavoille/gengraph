# À exécuter avec :
#   source tools/bash-completion.sh _build/tools/bash-completion _build/MANUAL.txt

GENGRAPH_COMPLETION_HELPER="$1 $2"

gengraph_completion() {
  export COMP_LINE COMP_POINT
  reply=$($GENGRAPH_COMPLETION_HELPER)
  if [[ "${reply::2}" = "- " ]]; then
    readarray -t COMPREPLY < <(compgen -o default "${reply:2}")
    readarray -t COMPREPLY < <(printf "%q\n" "${COMPREPLY[@]}")
  else
    COMPREPLY=($reply)
  fi
}

complete -o bashdefault -F gengraph_completion "${3:-gengraph}"
