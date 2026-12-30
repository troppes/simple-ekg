#!/bin/sh
set -eu

cd "$(dirname "$0")"
build_dir=$(mktemp -d)
trap 'rm -rf "$build_dir"' EXIT

run_test() {
  name=$1
  shift
  c++ -std=c++17 -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all \
    "$name.cpp" "$@" -o "$build_dir/$name"
  "$build_dir/$name"
}

run_test test_simulated_source ../ekg/src/core/simulated_source.cpp
run_test test_wifi_form ../ekg/src/core/wifi_form.cpp ../ekg/src/core/ip_settings.cpp ../ekg/src/core/wifi_credentials.cpp
run_test test_command ../ekg/src/core/command.cpp ../ekg/src/core/simulated_source.cpp ../ekg/src/core/wifi_credentials.cpp
