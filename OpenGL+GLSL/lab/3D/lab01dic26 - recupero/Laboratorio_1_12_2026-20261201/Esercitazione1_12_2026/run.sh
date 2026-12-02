#!/bin/bash
set -e

export PATH="/opt/homebrew/bin:/opt/homebrew/sbin:$PATH"
cd "$(dirname "$0")"

cmake -B build
cmake --build build

if [ "$1" = "neve" ]; then
  shift
  ./Esercitazione_Neve "$@"
else
  ./Esercitazione_Geometrie "$@"
fi
