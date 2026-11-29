# Runner Recipes

## Install

```powershell
pip install -e .
```

## Run

```powershell
lavic-api-regression run --config .\examples\lavic-config.yaml --endpoints .state\endpoints.json --report .state\run-report.json
```

## Run With Mock Data

```powershell
lavic-api-regression run --config .\examples\lavic-config.yaml --endpoints .state\endpoints.json --report .state\run-report.json --mock-data .\examples\mock-data.json
```

## Record And Generate Mock Data

```powershell
lavic-api-regression record --config .\examples\lavic-config.yaml --endpoints .state\endpoints.json --record-output .state\record-report.json --mock-output .state\mock-data.generated.json --mock-data .\examples\mock-data.json
```

## Mock Data Notes

- `global` applies to every request.
- `endpoints` can override by `METHOD /path`, `/path`, or `methodName`.
