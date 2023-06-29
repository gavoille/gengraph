#! /bin/bash

complete -efv -C $(realpath "$1"/tools/bash-completion) "${2:-gengraph}"
