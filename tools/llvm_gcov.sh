#!/bin/bash
# Bazel's collect_cc_coverage.sh invokes $GCOV with two different modes:
#   1) "merge -output <profdata> <profraw...>" → delegate to llvm-profdata
#   2) gcov-style arguments → delegate to llvm-cov gcov
if [[ "$1" == "merge" ]]; then
  exec /Library/Developer/CommandLineTools/usr/bin/llvm-profdata "$@"
else
  exec /Library/Developer/CommandLineTools/usr/bin/llvm-cov gcov "$@"
fi
