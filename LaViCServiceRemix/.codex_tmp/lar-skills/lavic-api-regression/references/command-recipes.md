# Command Recipes

## Install

Run this in the project root:

```powershell
pip install -e .
```

## Discovery Decision

- Use `discover-java` when Java controller source is available.
- Use `discover-openapi` when only an OpenAPI file is available.

## Commands

Discover from Java:

```powershell
lavic-api-regression discover-java --source-dir <source-dir> --output .state/endpoints.json
```

Discover from OpenAPI:

```powershell
lavic-api-regression discover-openapi --spec <spec-file> --service <service-name> --output .state/endpoints.json
```

Diff snapshots:

```powershell
lavic-api-regression diff --old .state/endpoints-old.json --new .state/endpoints.json --output .state/endpoints-diff.json
```

Run regression:

```powershell
lavic-api-regression run --config .\examples\lavic-config.yaml --endpoints .state\endpoints.json --report .state\run-report.json
```

## Configuration Notes

- `base_url` should point at the deployed gateway.
- `service_prefixes` should match the actual gateway prefixes of the deployed environment.
- `auth.credentials` should normally use environment variables.
- `default_headers` can provide `X-UserId` or similar headers required by the service.

## Output Files

- `.state/endpoints.json`: current endpoint snapshot
- `.state/endpoints-diff.json`: diff result between snapshots
- `.state/run-report.json`: execution summary and per-endpoint results
