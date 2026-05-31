#!/usr/bin/env bash
# Compare BUILDER Run console dumps against all committed golden files.
# Usage: run_builder_golden_suite.sh /path/to/raw_dump.txt
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
RAW="${1:?Usage: $0 /path/to/raw_dump.txt}"

GOLDEN_DIR="$ROOT/tests/golden/builder"
FAIL=0

for golden in "$GOLDEN_DIR"/*.console.txt; do
  [[ -f "$golden" ]] || continue
  echo "==> $golden"
  if ! python3 "$ROOT/scripts/compare_builder_run_golden.py" "$golden" "$RAW"; then
    FAIL=1
  fi
done

if [[ "$FAIL" -ne 0 ]]; then
  echo "Golden suite FAILED" >&2
  exit 1
fi

echo "Golden suite OK"
