#!/usr/bin/env bash
set -euo pipefail
# Native Qt/C++ guard tests use the same build image as the engine.
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
image="${GAEACTOR_BUILD_BASE_IMAGE:-ghcr.io/gaeaincloud/gaeactor-build-base:latest}"
docker run --rm -v "${ROOT}:/workspace:ro" -w /workspace "$image" bash -lc '
  qt=/opt/Qt/5.15.2/gcc_64
  g++ -std=c++17 -fPIC -pthread -I"$qt/include" -I"$qt/include/QtCore" \
    GaeactorEngineDynaModex/dyniel/runtime-control/tests/guard-test.cpp \
    -L"$qt/lib" -Wl,-rpath,"$qt/lib" -lQt5Core -o /tmp/runtime-guard-test
  /tmp/runtime-guard-test
'
