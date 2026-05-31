#!/usr/bin/env bash
# Déprécié : environnement unifié via install_signalstudio_python.sh
set -euo pipefail
echo "Note: install_iclabel_python_deps.sh redirige vers l'environnement Python unifié." >&2
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
exec "${ROOT}/scripts/install_signalstudio_python.sh"
