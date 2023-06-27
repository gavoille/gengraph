#! /bin/sh

cd `dirname "$0"`

if [ "$1" = debug ]; then
  make debug -j9
  shift
  _build/debug/gengraph "$@"
elif [ "$1" = backtrace ]; then
  make debug -j9
  shift
  [ "$DEBUGGER" ] || DEBUGGER="gdb -ex"
  echo "Debugging command: $DEBUGGER \"run ${*@Q}\" ${DEBUGGER##* } bt _build/debug/gengraph < /dev/null"
  $DEBUGGER "run ${*@Q}" ${DEBUGGER##* } bt _build/debug/gengraph < /dev/null
elif [ "$1" = valgrind ]; then
  make debug -j9
  shift
  valgrind _build/debug/gengraph "$@"
else
  make -j9
  _build/gengraph "$@"
fi
