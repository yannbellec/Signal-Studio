#!/usr/bin/env bash
# Installe les dépendances Python ICLabel dans third_party/iclabel_pydeps (layout pip --target).
# À lancer depuis la racine du dépôt avant le build pour que CMake les copie dans le .app.
#
# Usage : bash scripts/install_iclabel_python_deps.sh
#
# Réseau requis (PyPI). Taille indicative : plusieurs centaines de Mo (numpy, scipy, mne…).

set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
DEST="$ROOT/third_party/iclabel_pydeps"
mkdir -p "$DEST"

echo "Installation ICLabel Python deps -> $DEST"
# Installation dans DEST uniquement (pas le site-packages système ; évite PEP 668 sur Homebrew).
python3 -m pip install --upgrade --target "$DEST" \
  "mne-icalabel>=0.7" \
  "onnxruntime>=1.16"

if [[ ! -d "$DEST/mne_icalabel" ]]; then
  echo "Échec : mne_icalabel absent sous $DEST"
  exit 1
fi

# Même interprète au runtime (les .so numpy/scipy dépendent de la version Python).
PYTHON_FOR_ICLABEL="$(command -v python3)"
echo "$PYTHON_FOR_ICLABEL" > "$ROOT/third_party/iclabel_python_executable.txt"
echo "Python enregistré pour l’app : $PYTHON_FOR_ICLABEL"

echo "OK. Relancez le build CMake pour copier iclabel_pydeps + iclabel_python_executable.txt dans le bundle."
