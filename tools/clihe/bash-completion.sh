_gengraph_complete() {
  export COMP_LINE COMP_POINT

  COMPREPLY=()

  while read line; do
    COMPREPLY+=( "$line" )
  done < <("$_GENGRAPH_COMPLETE_HELPER" "$_GENGRAPH_MANUAL")

  if [[ "${COMPREPLY[0]::2}" = "--- " || "${COMPREPLY[0]}" = --- ]]; then
    curArgBeg=${COMPREPLY[0]:2}
    unset COMPREPLY[0]
    while read line; do
      COMPREPLY+=( "$line" )
    done < <(compgen -o default "$curArgBeg")
  fi
}

complete -o filenames -o bashdefault -F _gengraph_complete "${3:-gengraph}"

_GENGRAPH_COMPLETE_HELPER="$1"
_GENGRAPH_MANUAL="$2"
