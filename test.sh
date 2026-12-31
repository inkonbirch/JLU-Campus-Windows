#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
g++ -std=c++17 -pthread -I. Native/Core/Session.cpp Native/Tests/Session.cpp encrypt/{md4,md5,sha1}.cpp -o "$tmp/session"
"$tmp/session"
g++ -std=c++17 -I. Native/Tests/Rules.cpp -o "$tmp/rules"
"$tmp/rules"
g++ -std=c++17 -I. Native/Tests/Layout.cpp -o "$tmp/layout"
"$tmp/layout"
