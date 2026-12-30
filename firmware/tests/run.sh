#!/bin/sh
set -eu

cd "$(dirname "$0")"
build_dir=$(mktemp -d)
trap 'rm -rf "$build_dir"' EXIT

# Building all of core/ and app/ here also proves that they don't need Arduino code.
sources="../ekg/src/core/*.cpp ../ekg/src/app/*.cpp"
flags="-std=c++17 -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all"

pids=""
for source in $sources; do
  c++ $flags -c "$source" -o "$build_dir/$(basename "$source" .cpp).o" &
  pids="$pids $!"
done
for pid in $pids; do wait "$pid"; done

for test in test_*.cpp; do
  name=$(basename "$test" .cpp)
  echo "$name"
  c++ $flags "$test" "$build_dir"/*.o -o "$build_dir/$name"
  "$build_dir/$name"
done

if command -v node > /dev/null; then
  echo "test_live_page"
  node test_live_page.mjs
else
  echo "SKIPPED test_live_page: it needs Node.js"
fi
