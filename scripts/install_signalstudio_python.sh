#!/usr/bin/env bash
# Environnement Python unifié Signal Studio → third_party/signalstudio_venv
# (import EEG MNE/HDF5, ICA, events, ICLabel, Naive Bayes/QDA).
#
# Usage:
#   bash scripts/install_signalstudio_python.sh
#   SIGNALSTUDIO_FORCE_VENV=1 bash scripts/install_signalstudio_python.sh  # recrée le venv
#
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
VENV="${ROOT}/third_party/signalstudio_venv"
MARKER="${ROOT}/third_party/signalstudio_python_executable.txt"
ICLABEL_MARKER="${ROOT}/third_party/iclabel_python_executable.txt"
REQ="${ROOT}/requirements.txt"
LOCK="${ROOT}/requirements-lock.txt"
VERIFY="${ROOT}/scripts/verify_signalstudio_python.py"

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

if [[ "${SIGNALSTUDIO_FORCE_VENV:-0}" == "1" ]]; then
  echo "Recréation forcée du venv: $VENV"
  rm -rf "$VENV"
fi

echo "Base Python: $BASE_PY"
if [[ ! -x "${VENV}/bin/python" && ! -x "${VENV}/Scripts/python.exe" ]]; then
  "$BASE_PY" -m venv "$VENV"
fi

if [[ -x "${VENV}/bin/python" ]]; then
  PY_EXE="${VENV}/bin/python"
elif [[ -x "${VENV}/Scripts/python.exe" ]]; then
  PY_EXE="${VENV}/Scripts/python.exe"
else
  echo "Échec création venv: $VENV" >&2
  exit 1
fi

"$PY_EXE" -m pip install --upgrade pip
"$PY_EXE" -m pip install -r "$REQ"

printf '%s' "$PY_EXE" > "$MARKER"
printf '%s' "$PY_EXE" > "$ICLABEL_MARKER"
echo "Marqueurs écrits:"
echo "  $MARKER"
echo "  $ICLABEL_MARKER"
echo "Interpréteur: $PY_EXE"

"$PY_EXE" "$VERIFY"
"$PY_EXE" -m pip freeze > "$LOCK"
echo "Lockfile: $LOCK"
echo ""
echo "Prochaine étape: recompilez Signal Studio pour copier le venv dans le bundle (.app)."
