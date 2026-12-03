#!/bin/bash
set -e

export PATH="/opt/homebrew/bin:/opt/homebrew/sbin:$PATH"
cd "$(dirname "$0")"

cmake -B build
cmake --build build

./PopolareScena3D "$@"
