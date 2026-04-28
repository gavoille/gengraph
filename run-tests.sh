#!/bin/bash

SUBDIR=$1
if [ -z "$SUBDIR" ]; then
  TEST_FILES=$(find _build/test -type f -executable)
else
  TEST_FILES=$(find _build/test/$SUBDIR -type f -executable)
fi

export UBSAN_OPTIONS=halt_on_error=1,exitcode=40
export ASAN_OPTIONS=halt_on_error=1,exitcode=40

options="--leak-check=full --show-reachable=yes --track-origins=yes --error-exitcode=69"

last_exit_code=0
n=0

for exe in $TEST_FILES; do

  if [ -n "$VALGRIND" ]; then
    valgrind $options ./$exe
  else
    ./$exe
  fi

  current_exit_code=$?
  if [ "$current_exit_code" -ne 0 ]; then
    last_exit_code=$current_exit_code
  fi

  n=$((n + 1))
done

exit $last_exit_code
