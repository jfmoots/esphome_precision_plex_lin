#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
bin=$(mktemp -t lin-test)
trap 'rm "$bin"' EXIT
clang++ -std=c++17 -Wno-format-security -Itests -Iesphome/components/precision_plex_lin tests/test.cpp -o "$bin"
"$bin"
