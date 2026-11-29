# Base Image Build

The base image is built locally (or on a self-hosted runner) because the tarballs are not stored in GitHub.

## Required assets

Place these files under `assets/` (gitignored):

- amd64 native image:
  - `assets/3rd_linux_amd64_<yyyymmdd>.tar.gz`
  - `assets/gaeactor_linux_amd64_empty.tar.gz`
- arm64 native/cross images:
  - `assets/3rd_linux_arm64_<yyyymmdd>.tar.gz`
  - `assets/gaeactor_linux_arm64_empty.tar.gz`

Base-image build overrides passed through `THIRD_TARBALL*` and `EMPTY_TARBALL*`
must also resolve under `assets/`, because the Dockerfiles copy them from the
local build context.

Optional source cache for rebuilding proprietary/private deps is under `3rd_src/` (gitignored):

- `3rd_src/afsimsdk`
- `3rd_src/matlab2022b_sdk`

## Build arm64 3rd tarball from local workspace

```bash
SKIP_AUDIT=1 ./scripts/build_third_tarball_arm64.sh
```

This produces `assets/3rd_linux_arm64_<yyyymmdd>.tar.gz` by filtering non-arm64 ELF files from `3rd/lnx`.
If you need the slower full-tree audit, unset `SKIP_AUDIT`.

## Cache amd64 empty template from base image

Instead of extracting every run, cache the amd64 template once in `assets/`:

```bash
BASE_IMAGE=ghcr.io/gaeaincloud/gaeactor-build-base:latest \
OUT_FILE=assets/gaeactor_linux_amd64_empty.tar.gz \
./scripts/extract_empty_template_from_image.sh
```

Refresh this file only when your base-image tag changes.

## Build arm64 empty template from cached amd64 template

```bash
ARM_UBUNTU_TAR=/path/to/ubuntu_arm64.tar \
./scripts/build_empty_template_arm64.sh
```

This script:

- unpacks `assets/gaeactor_linux_amd64_empty.tar.gz`
- overlays arm64 build outputs (`deploy_bin/...`) and `3rd/lnx` arm64 libs
- replaces `ubuntu.tar`
- audits ELF architecture (`arm64`)
- writes `assets/gaeactor_linux_arm64_empty.tar.gz`

## Build locally

By default the helper scripts build local tags only. Set `PUSH=1` only when you
intend to publish to GHCR.

amd64 native:

```bash
./scripts/build_base_image.sh 20251222
```

This script tags locally:

```
ghcr.io/gaeaincloud/gaeactor-build-base:20251222
ghcr.io/gaeaincloud/gaeactor-build-base:latest
```

The script selects the newest `assets/3rd_linux_amd64_*.tar.gz` by default. Set `THIRD_TARBALL` to override.

For arm64 native image build on an ARM host:

```bash
./scripts/build_base_image_native_arm64.sh 20251222
```

This script tags locally:

```
ghcr.io/gaeaincloud/gaeactor-build-base:native-arm64-20251222
ghcr.io/gaeaincloud/gaeactor-build-base:native-arm64-latest
```

This script honors standard proxy env vars such as `HTTP_PROXY`, `HTTPS_PROXY`, and `NO_PROXY`.

For arm64 cross image build on an amd64 host:

```bash
./scripts/build_base_image_cross.sh 20251222
```

This script tags locally:

```
ghcr.io/gaeaincloud/gaeactor-build-base:cross-arm64-20251222
ghcr.io/gaeaincloud/gaeactor-build-base:cross-arm64-latest
```

## Push to GHCR

1) Log in to GHCR (use a PAT with `write:packages`):

```bash
echo "$GHCR_PAT" | docker login ghcr.io -u "$GHCR_USERNAME" --password-stdin
```

2) Build and push:

```bash
PUSH=1 ./scripts/build_base_image.sh 20251222
```

This script tags and pushes both `20251222` and `latest` to:

```
ghcr.io/gaeaincloud/gaeactor-build-base
```

For arm64 native image build on an ARM host:

```bash
PUSH=1 ./scripts/build_base_image_native_arm64.sh 20251222
```

This script tags:

```
ghcr.io/gaeaincloud/gaeactor-build-base:native-arm64-20251222
ghcr.io/gaeaincloud/gaeactor-build-base:native-arm64-latest
```

For arm64 cross image build and push:

```bash
PUSH=1 ./scripts/build_base_image_cross.sh 20251222
```

This script tags and pushes:

```
ghcr.io/gaeaincloud/gaeactor-build-base:cross-arm64-20251222
ghcr.io/gaeaincloud/gaeactor-build-base:cross-arm64-latest
```

## Updating the base image

- Update `Dockerfile.base`, `Dockerfile.base.native-arm64`, or `Dockerfile.base.cross`, or replace the tarballs in `assets/`.
- Keep ELF-audit tooling available in images (both `file` and `readelf` are expected for diagnostics).
- Rebuild and push a new dated tag.
- CI uses `latest` for amd64 and `cross-arm64-latest` for arm64; pin tags by editing `.github/workflows/build-release.yml` if needed.
