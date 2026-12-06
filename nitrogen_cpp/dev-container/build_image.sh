#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
IMAGE="nitrogen-dev"
TAG="latest"

echo "Building image ${IMAGE}:${TAG} from ${SCRIPT_DIR}/Dockerfile ..."
docker build \
    --tag "${IMAGE}:${TAG}" \
    --file "${SCRIPT_DIR}/Dockerfile" \
    "${SCRIPT_DIR}"

echo "Done. Image ${IMAGE}:${TAG} is ready."
