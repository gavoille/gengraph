#! /bin/sh

cd `dirname "$0"`
MAKE=make
command -v gmake > /dev/null && MAKE=gmake

case "$1" in
  merge)
	  echo "Merging src/*.h, src/*.c, src/*/*.h, src/*/*.c, tools/*.c, MANUAL.txt, CHANGELOG.txt, into gengraph.c..."
	  exec 3> gengraph.c
	  for file in src/*.h src/*.c src/*/*.h src/*/*.c tools/bash-completion.c tools/generate-html-manual.c; do
		  (echo "/////-- $file"; echo) >& 3
		  cat "$file" >& 3
		  (echo; echo) >& 3
	  done
	  for file in MANUAL.txt CHANGELOG.txt; do
		  echo "/*****-- $file" >& 3
		  echo >& 3
		  cat "$file" >& 3
		  (echo; echo) >& 3
	  done
	  echo "--*****/" >& 3
	  exec 3>& -
	  echo "Done."
	  ;;

  debug)
    $MAKE debug -j9 >& 2 || exit
    shift
    [ "$1" = -- ] && shift
    _build/debug/gengraph "$@"
    ;;

  backtrace)
    $MAKE debug -j9 >& 2 || exit
    shift
    [ "$1" = -- ] && shift
    [ "$DEBUGGER" ] || DEBUGGER="gdb -ex"
    echo "Debugging command: $DEBUGGER \"run ${*@Q}\; bt\" ${DEBUGGER##* } _build/debug/gengraph < /dev/null"
    $DEBUGGER "run ${*@Q}" ${DEBUGGER##* } bt _build/debug/gengraph < /dev/null
    ;;

  valgrind)
    $MAKE debug -j9 >& 2 || exit
    shift
    [ "$1" = -- ] && shift
    valgrind _build/debug/gengraph "$@"
    ;;

  *)
    $MAKE -j9 >& 2 || exit
    [ "$1" = -- ] && shift
    _build/gengraph "$@"
esac
