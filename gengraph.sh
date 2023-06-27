#! /bin/sh

cd `dirname "$0"`
MAKE=make
command -v gmake && MAKE=gmake

if [ "$1" = debug ]; then
  $MAKE debug -j9
  shift
  _build/debug/gengraph "$@"
elif [ "$1" = backtrace ]; then
  $MAKE debug -j9
  shift
  [ "$DEBUGGER" ] || DEBUGGER="gdb -ex"
  echo "Debugging command: $DEBUGGER \"run ${*@Q}\" ${DEBUGGER##* } bt _build/debug/gengraph < /dev/null"
  $DEBUGGER "run ${*@Q}" ${DEBUGGER##* } bt _build/debug/gengraph < /dev/null
elif [ "$1" = valgrind ]; then
  $MAKE debug -j9
  shift
  valgrind _build/debug/gengraph "$@"
else
  $MAKE -j9
  _build/gengraph "$@"
fi
