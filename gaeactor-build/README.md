# gaeactor-build

This project builds Gaeactor packages from the engine-related source trees that live in the monorepo root.

## Outputs

- `dist/gaeactor_release_<version>_linux_amd64.tar.gz`
- `dist/gaeactor_debug_<version>_linux_amd64.tar.gz`
- `dist/gaeactor_release_<version>_linux_arm64.tar.gz`
- `dist/gaeactor_debug_<version>_linux_arm64.tar.gz`

For backward compatibility, amd64 builds also emit legacy tarball names without the `_linux_amd64` suffix.

## Local Build

From `LaViCDeploy`:

```bash
./scripts/dev/build-engine.sh
```

Or directly from `gaeactor-build`:

```bash
export WORKSPACE_ROOT=/path/to/LaViC-Mono
export BRANCH_NAME=develop
export BUILD_NUMBER=local
export TARGET_ARCH=amd64
export BUILD_MODE=native
./scripts/build_packages.sh
```

For arm64 cross-packaging on an amd64 host:

```bash
export WORKSPACE_ROOT=/path/to/LaViC-Mono
export BRANCH_NAME=develop
export BUILD_NUMBER=local
export TARGET_ARCH=arm64
export BUILD_MODE=cross
./scripts/build_packages.sh
```

## Dependency Inputs

- third-party dependency tarballs come from `assets/` or the configured base image assets
- `THIRD_DIR` and `THIRD_DIR_ARM64` are unsupported
- use `THIRD_TARBALL` and `THIRD_TARBALL_ARM64` for overrides

## CI Model

- root monorepo workflows build packages from this directory
- release workflows still trigger on `release_*`
- service image workflows consume monorepo-built gaeactor artifacts instead of downloading them from another repository

## Base Images

Use the existing helper scripts to build or refresh base images:

- `./scripts/build_base_image.sh`
- `./scripts/build_base_image_cross.sh`
- `./scripts/build_base_image_native_arm64.sh`

These scripts build local tags by default. Set `PUSH=1` only when you want to
publish those tags to GHCR.

See `docs/base-image.md` for asset expectations and push details.
