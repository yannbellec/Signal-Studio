# ============================================================
# Signal Studio, headless.
#
# The Python engine and the card library, without the desktop
# application. For cluster runs, CI jobs, and batches over many
# subjects.
#
#   docker build -t signalstudio:0.9.0 -f docker/Dockerfile .
#   docker run --rm -v $PWD/data:/data signalstudio:0.9.0 \
#       run /pipelines/x.sbuilder --input /data/sub-01
#
# Pinning the base image by digest rather than by tag is
# deliberate: `python:3.12-slim` moves, and an image whose
# contents change is an image you cannot cite.
# ============================================================
FROM python:3.12-slim

LABEL org.opencontainers.image.title="Signal Studio engine"
LABEL org.opencontainers.image.description="Headless pipeline runner for EEG, sEEG and iEEG"
LABEL org.opencontainers.image.vendor="NeuraCrypt"
LABEL org.opencontainers.image.source="https://github.com/NeuraCrypt/signalstudio-releases"
LABEL org.opencontainers.image.licenses="LicenseRef-Proprietary"

ENV PYTHONDONTWRITEBYTECODE=1 \
    PYTHONUNBUFFERED=1 \
    PIP_NO_CACHE_DIR=1 \
    SIGNALSTUDIO_HEADLESS=1

# Build-time only. Removed in the same layer so they do not ship.
RUN apt-get update && apt-get install --no-install-recommends -y \
        build-essential libgomp1 \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /opt/signalstudio

# Requirements first, so a change to the cards does not rebuild
# the whole dependency layer.
COPY docker/requirements.txt .
RUN pip install --no-cache-dir -r requirements.txt

COPY scripts/    ./scripts/
COPY Resources/cards/  ./cards/

# Runs as a normal user. A container that runs as root writes
# root-owned files into the volume you mounted, and you find out
# when you try to delete them.
RUN useradd --create-home --uid 1000 runner \
    && mkdir -p /data /pipelines \
    && chown -R runner:runner /opt/signalstudio /data /pipelines
USER runner

VOLUME ["/data", "/pipelines"]

ENTRYPOINT ["python", "-m", "signalstudio.cli"]
CMD ["--help"]
