# Discovery Recipes

## Decide The Source

- Use `discover-java` for Java Spring source.
- Use `discover-openapi` for Swagger/OpenAPI files.

## Commands

```powershell
pip install -e .
```

```powershell
lavic-api-regression discover-java --source-dir <repo-or-module-dir> --output .state/endpoints.json
```

```powershell
lavic-api-regression discover-openapi --spec <openapi.yaml|json> --service <service-name> --output .state/endpoints.json
```
