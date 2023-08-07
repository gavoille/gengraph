_gengraph_complete() {
  export COMP_LINE COMP_POINT
  readarray -t COMPREPLY < <("$_GENGRAPH_COMPLETE_HELPER" "$_GENGRAPH_MANUAL")
  if [[ "${COMPREPLY[0]::2}" = "- " ]]; then
    curArgBeg=${COMPREPLY[0]:2}
    unset COMPREPLY[0]
    readarray -t COMPREPLY -O ${#COMPREPLY[@]} < <(compgen -o default "$curArgBeg")
  fi
}

complete -o filenames -o bashdefault -F _gengraph_complete "${3:-gengraph}"

_GENGRAPH_COMPLETE_HELPER="$1"
_GENGRAPH_MANUAL="$2"
