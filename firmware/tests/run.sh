#!/bin/sh
set -eu

cd "$(dirname "$0")"
build_dir=$(mktemp -d)
trap 'rm -rf "$build_dir"' EXIT

c++ -std=c++17 -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all \
  test_simulated_source.cpp ../ekg/src/simulated_source.cpp \
  -o "$build_dir/test_simulated_source"
"$build_dir/test_simulated_source"
