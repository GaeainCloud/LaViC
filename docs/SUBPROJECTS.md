# Subprojects

Short, practical summaries of each active monorepo project root. Update as ownership and entry points evolve.

## Index

- `CppSharedArtifacts` — C++ shared libs and utilities used by Gaeactor and related modules.
- `Deconflictor` — Deconfliction core + optional Qt GUI.
- `GaeactorEngine` — Core Gaeactor simulation engine and modules.
- `GaeactorEngineDynaModex` — Dynamics modeling extension (MATLAB/Simulink integration).
- `LaViC3DWEB` — Web front-end (Vue 3 + Vite + Cesium).
- `LaViCDeploy` — Local deployment and full-debug operator scripts.
- `LaViCServiceRemix` — LaViC backend services (Spring Boot/Spring Cloud).
- `MPAR` — MPAR core, workbench, and service.
- `SAR` — SAR (Synthetic Aperture Radar) core and runtime.
- `gaeactor-build` — Build and release packaging pipeline for gaeactor artifacts.

## CppSharedArtifacts

Purpose: Shared C++ libraries and utilities used by the Gaeactor ecosystem (crash logging, utils, presentation, geometry/triangle, etc.).
Key tech: C++ with CMake and Qt `.pro` project files.
Entry points: `CppSharedArtifacts/CMakeLists.txt`, `CppSharedArtifacts/projects/`, `CppSharedArtifacts/build-sdk-src-lnx.sh`.

## Deconflictor

Purpose: Deconfliction subsystem with a core library and an optional Qt GUI.
Key tech: C++ with CMake/Qt; depends on gaeactor environment/presentation components.
Entry points: `Deconflictor/CMakeLists.txt`, `Deconflictor/Deconflictor-gui/main.cpp`.

## GaeactorEngine

Purpose: Core Gaeactor simulation engine with modules for comms, environment, event engine, agents, interactions, transmit, viewer, tools, and tests.
Key tech: C++ with CMake/Qt; many `gaeactor-*` modules.
Entry points: `GaeactorEngine/CMakeLists.txt`, `GaeactorEngine/gaeactor-engine/`, `GaeactorEngine/gaeactor-viewer/`.

## GaeactorEngineDynaModex

Purpose: Dynamics modeling extension for Gaeactor with MATLAB/Simulink integration and runtime components (e.g., dyniel).
Key tech: C++/Qt; MATLAB/Simulink-generated shared libraries.
Entry points: `GaeactorEngineDynaModex/README.md`, `GaeactorEngineDynaModex/dyniel/`, `GaeactorEngineDynaModex/Resources/`.

## LaViC3DWEB

Purpose: Web front-end for 3D visualization and UI.
Key tech: Vue 3 + Vite + Cesium + Ant Design Vue + ElementUI + Tailwind + DaisyUI.
Entry points: `LaViC3DWEB/package.json`, `LaViC3DWEB/src/`, `LaViC3DWEB/vite.config.js`.

## LaViCDeploy

Purpose: Local deployment package and source-based full-debug operator workflow for the monorepo.
Key tech: Docker Compose, Bash automation, host-run backend/frontend control scripts.
Entry points: `LaViCDeploy/docker-compose.yml`, `LaViCDeploy/docker-compose.dev-infra.yml`, `LaViCDeploy/scripts/dev/`.

## LaViCServiceRemix

Purpose: Backend service suite for LaViC (entities, core simulation services, gateway, GIS, evaluation, user/tenant, etc.).
Key tech: Java, Spring Boot/Spring Cloud, Maven multi-module.
Entry points: `LaViCServiceRemix/pom.xml`, `LaViCServiceRemix/lavic_core/`, `LaViCServiceRemix/lavic_gateway/`.
Release dependency note: core image workflows consume gaeactor package artifacts built inside this monorepo.

## MPAR

Purpose: MPAR subsystem with core library, workbench UI, and service components.
Key tech: C++ with CMake.
Entry points: `MPAR/CMakeLists.txt`, `MPAR/mparcore/`, `MPAR/MPAR-Workbench/`, `MPAR/MPAR-Service/`.

## SAR

Purpose: SAR (Synthetic Aperture Radar) signal/model subsystem with runtime and core components, plus MATLAB assets.
Key tech: C++ with CMake; MATLAB assets/scripts.
Entry points: `SAR/CMakeLists.txt`, `SAR/sarcore/`, `SAR/sar_runtime/`, `SAR/MATLAB/`.

## gaeactor-build

Purpose: Build and publish gaeactor release/debug package artifacts from monorepo-local engine sources.
Key tech: CMake, shell scripts, Docker images, GitHub Actions.
Entry points: `gaeactor-build/scripts/build_packages.sh`, `gaeactor-build/scripts/package.sh`, root `.github/workflows/`.
Cross-arch operator guide: `docs/ENGINE_BUILD_ARCH_GUIDE.md`.
