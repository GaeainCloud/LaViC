# LaViC-Mono

LaViC-Mono is the single-repository workspace for the active LaViC system.

## Active Project Roots

- `CppSharedArtifacts`
- `Deconflictor`
- `GaeactorEngine`
- `GaeactorEngineDynaModex`
- `LaViC3DWEB`
- `LaViCDeploy`
- `LaViCServiceRemix`
- `MPAR`
- `SAR`
- `gaeactor-build`

## Branch Model

- Daily work merges into `develop`.
- `main` remains the protected release branch.
- `release_*` branches are cut from `main` for release preparation and publishing.

## Local Dev Entry Point

For the default local full-stack flow:

```bash
cd LaViCDeploy
cp .env.dev.example .env.dev
./scripts/dev/start-all.sh
```

Use `./scripts/dev/stop-all.sh` to stop the local stack.

## Migration Record

The monorepo import source snapshots are recorded in `docs/migration/source-snapshots.md`.

## License

LaViC's first-party code and first-party assets in the bundled
[forest-fire scenario](runtime-agent/examples/workspace-forest-fire/lavic-scenario/forest-fire-lavic-scenario.zip)
are licensed under the [Apache License, Version 2.0](LICENSE).

Bundled third-party components are governed by their own license terms. See
[Third-party notices](THIRD_PARTY_NOTICES.md) for retained licenses and the
corresponding source for FFTW.
