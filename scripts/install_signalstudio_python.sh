#!/usr/bin/env bash
# Crée third_party/signalstudio_venv et installe requirements.txt (numpy, scipy, sklearn, pyxdf…).
# Écrit third_party/signalstudio_python_executable.txt (chemin absolu vers le Python du venv).
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
VENV="${ROOT}/third_party/signalstudio_venv"
MARKER="${ROOT}/third_party/signalstudio_python_executable.txt"
REQ="${ROOT}/requirements.txt"

if [[ ! -f "$REQ" ]]; then
  echo "Fichier manquant: $REQ" >&2
  exit 1
fi

if [[ -x "/opt/homebrew/bin/python3" ]]; then
  BASE_PY="/opt/homebrew/bin/python3"
elif command -v python3 >/dev/null 2>&1; then
  BASE_PY="$(command -v python3)"
else
  echo "python3 introuvable (Homebrew ou PATH)." >&2
  exit 1
fi

echo "Base Python: $BASE_PY"
"$BASE_PY" -m venv "$VENV"
"$VENV/bin/python" -m pip install --upgrade pip
"$VENV/bin/python" -m pip install -r "$REQ"

PY_EXE="$VENV/bin/python"
printf '%s' "$PY_EXE" > "$MARKER"
echo "Marqueur écrit: $MARKER"
echo "Interpréteur: $PY_EXE"
"$PY_EXE" -c "import numpy, scipy, sklearn; import pyxdf; print('Imports OK')"
