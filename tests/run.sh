#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
build="$(mktemp -d)"
trap 'rm -rf "$build"' EXIT
"${CXX:-c++}" -std=c++17 -Wall -Wextra -Werror -I components/homelab_ampel tests/test_status.cpp -o "$build/test"
"$build/test"
echo 'Homelab-Ampel model: OK'
