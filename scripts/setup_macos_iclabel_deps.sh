#!/usr/bin/env bash
# Installe les dépendances NEURICA ICLabel sur macOS :
#  1) ONNX Runtime précompilé dans third_party/onnxruntime (pour le lien CMake)
#  2) Copie iclabel_dnn.onnx depuis mne-icalabel (venv local) vers Application Support
#
# Usage : depuis la racine du dépôt :  bash scripts/setup_macos_iclabel_deps.sh

set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
ORT_VERSION="${ORT_VERSION:-1.17.3}"

arch="$(uname -m)"
case "$arch" in
  arm64) ORT_ARCHIVE="onnxruntime-osx-arm64-${ORT_VERSION}.tgz" ;;
  x86_64) ORT_ARCHIVE="onnxruntime-osx-x64-${ORT_VERSION}.tgz" ;;
  *) echo "Architecture non supportée : $arch"; exit 1 ;;
esac

mkdir -p "$ROOT/third_party"

if [[ ! -d "$ROOT/third_party/iclabel_pydeps/mne_icalabel" ]]; then
  echo "Installation paquets Python ICLabel (mne-icalabel, onnxruntime)..."
  bash "$ROOT/scripts/install_signalstudio_python.sh"
else
  echo "Paquets Python ICLabel déjà présents : third_party/iclabel_pydeps"
fi

if [[ ! -f "$ROOT/third_party/onnxruntime/lib/libonnxruntime.dylib" ]]; then
  echo "Téléchargement ONNX Runtime ${ORT_VERSION} (${ORT_ARCHIVE})..."
  curl -L --fail -o "$ROOT/third_party/$ORT_ARCHIVE" \
    "https://github.com/microsoft/onnxruntime/releases/download/v${ORT_VERSION}/${ORT_ARCHIVE}"
  tar xzf "$ROOT/third_party/$ORT_ARCHIVE" -C "$ROOT/third_party"
  extracted="$ROOT/third_party/${ORT_ARCHIVE%.tgz}"
  mv "$extracted" "$ROOT/third_party/onnxruntime"
  rm -f "$ROOT/third_party/$ORT_ARCHIVE"
  echo "OK : $ROOT/third_party/onnxruntime"
else
  echo "ONNX Runtime déjà présent : third_party/onnxruntime"
fi

MODEL_DST_DIR="$HOME/Library/Application Support/Signal Studio/models"
MODEL_DST="$MODEL_DST_DIR/iclabel_dnn.onnx"
VENV="$ROOT/.venv-iclabel"

if [[ -f "$MODEL_DST" ]]; then
  echo "Modèle ICLabel déjà présent : $MODEL_DST"
else
  echo "Installation mne-icalabel (venv) pour extraire ICLabelNet.onnx..."
  python3 -m venv "$VENV"
  # shellcheck disable=SC1091
  source "$VENV/bin/activate"
  pip install -q mne-icalabel onnxruntime
  SRC="$(find "$VENV" -path '*/mne_icalabel/iclabel/network/assets/*.onnx' | head -1)"
  if [[ -z "${SRC:-}" ]] || [[ ! -f "$SRC" ]]; then
    echo "Impossible de trouver ICLabelNet.onnx dans le paquet mne-icalabel."
    exit 1
  fi
  mkdir -p "$MODEL_DST_DIR"
  cp "$SRC" "$MODEL_DST"
  echo "OK : modèle copié vers $MODEL_DST"
fi

echo ""
echo "Étapes suivantes :"
echo "  cmake -S \"$ROOT\" -B \"$ROOT/cmake-build-ss\""
echo "  cmake --build \"$ROOT/cmake-build-ss\" --target SignalStudio"
echo "Vérifier dans la sortie CMake :  ONNX Runtime: ... et SIGNALSTUDIO_WITH_ONNXRUNTIME=1"
