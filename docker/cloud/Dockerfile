# ============================================================
# Signal Studio Cloud machine.
#
# The full desktop application, shown in the browser with Selkies,
# plus the agent that bills, saves files and runs jobs.
#
#   docker build -f docker/cloud/Dockerfile \
#     --build-arg FLAVOR=cpu \
#     --build-arg SS_DEB_URL=https://github.com/NeuraCrypt/signalstudio-releases/releases/download/v0.9.0/signal-studio_0.9.0_amd64.deb \
#     -t signalstudio/cloud:cpu docker/cloud
#
# FLAVOR=gpu replaces the CPU build of PyTorch in the app's Python with
# the CUDA build, so deep learning cards use the GPU of the machine.
#
# Only port 8080 is exposed: nginx checks every request with the guard
# (agent/guard.py) before it reaches the desktop on port 3000.
# ============================================================
FROM ghcr.io/linuxserver/baseimage-selkies:ubuntunoble

ARG FLAVOR=cpu
ARG SS_DEB_URL
ARG TORCH_VERSION=2.12.0
ARG TORCH_INDEX=https://download.pytorch.org/whl/cu128

LABEL org.opencontainers.image.title="Signal Studio Cloud machine (${FLAVOR})"
LABEL org.opencontainers.image.source="https://github.com/yannbellec/Signal-Studio"
LABEL org.opencontainers.image.licenses="AGPL-3.0-or-later"

ENV TITLE="Signal Studio" \
    NO_DECOR=true \
    SS_FLAVOR=${FLAVOR} \
    PYTHONUNBUFFERED=1

# The application and what its WebView needs. xprintidle tells the agent
# when the user last touched the keyboard or the mouse.
RUN test -n "$SS_DEB_URL" || (echo "SS_DEB_URL is required" && exit 1) \
 && apt-get update \
 && apt-get install -y --no-install-recommends curl ca-certificates python3 xprintidle \
 && curl -fsSL "$SS_DEB_URL" -o /tmp/signal-studio.deb \
 && apt-get install -y --no-install-recommends /tmp/signal-studio.deb \
 && rm -f /tmp/signal-studio.deb \
 && rm -rf /var/lib/apt/lists/*

# GPU flavour: the CUDA build of PyTorch, in the Python the app ships.
RUN if [ "$FLAVOR" = "gpu" ]; then \
      PY=/opt/signal-studio/Resources/signalstudio_python/bin/python3; \
      test -x "$PY" || PY=$(ls /opt/signal-studio/Resources/signalstudio_python/bin/python3* | head -n1); \
      "$PY" -m pip install --no-cache-dir --upgrade "torch==${TORCH_VERSION}" --index-url "$TORCH_INDEX" \
      && "$PY" -c "import torch; print('torch', torch.__version__, 'cuda build', torch.version.cuda)"; \
    fi

COPY agent/ /opt/ss-cloud/
COPY root/ /

EXPOSE 8080
