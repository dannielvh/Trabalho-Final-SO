#!/usr/bin/env sh
set -eu

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
cd "$ROOT"

make all
python3 tools/run_experiments.py
python3 tools/plots.py --input "$ROOT/results.csv" --output "$ROOT/figs"
