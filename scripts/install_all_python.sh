#!/usr/bin/env bash
# Environnement Python unifié Signal Studio (import EEG, ICA, events, ICLabel, NB-QDA).
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
exec "${ROOT}/scripts/install_signalstudio_python.sh"
