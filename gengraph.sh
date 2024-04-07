#! /bin/sh

cd `dirname "$0"`
MAKE=make
command -v gmake > /dev/null && MAKE=gmake

merge() {
  (echo "$2-- $1"; echo) >& 3
  cat "$1" >& 3
  (echo; echo) >& 3
}

case "$1" in
  merge)
	  echo "Merging src/**.h, src/**.c, MANUAL.txt, CHANGELOG.txt, into gengraph.c..."
	  exec 3> gengraph.c
	  for folder in src/gengraph src/gengraph-formats src/clih src/gengraph-cli; do
	    for file in `find $folder -name '*.h' | sort` `find $folder -name '*.c' | sort`; do
		    merge "$file" "/////"
	    done
    done
	  for file in MANUAL.txt CHANGELOG.txt; do
	    merge "$file" "/*****"
	  done
	  echo "--*****/" >& 3
	  exec 3>& -
	  echo "Done."
	  ;;

  split)
    $MAKE split-all -j9 >& 2 || exit
    shift
    [ "$1" = -- ] && shift
    _build/gengraph "$@"
    ;;

  debug|split-debug)
    $MAKE "$1" -j9 >& 2 || exit
    shift
    [ "$1" = -- ] && shift
    _build/debug/gengraph "$@"
    ;;

  backtrace)
    $MAKE debug -j9 >& 2 || exit
    shift
    [ "$1" = -- ] && shift
    command -v lldb > /dev/null && DFL_DEBUGGER="lldb -o"
    command -v gdb > /dev/null && DFL_DEBUGGER="gdb -ex"
    [ "$DEBUGGER" ] || DEBUGGER=$DFL_DEBUGGER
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
