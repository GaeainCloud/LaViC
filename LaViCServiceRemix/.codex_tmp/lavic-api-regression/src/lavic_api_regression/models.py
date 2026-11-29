from __future__ import annotations

from dataclasses import asdict, dataclass, field
from typing import Any


@dataclass
class ParamInfo:
    name: str
    type: str
    source: str
    required: bool = False


@dataclass
class Endpoint:
    service: str
    controller: str
    method_name: str
    http_method: str
    path: str
    full_path: str
    params: list[ParamInfo] = field(default_factory=list)
    request_body_type: str | None = None
    request_body_schema: dict[str, Any] | None = None
    source_file: str = ""
    auth_required: bool = True
    skip_reason: str | None = None

    def to_dict(self) -> dict[str, Any]:
        data = asdict(self)
        data["params"] = [asdict(item) for item in self.params]
        return data

    @classmethod
    def from_dict(cls, payload: dict[str, Any]) -> "Endpoint":
        params = [ParamInfo(**item) for item in payload.get("params", [])]
        return cls(
            service=payload["service"],
            controller=payload.get("controller", ""),
            method_name=payload.get("method_name", ""),
            http_method=payload["http_method"],
            path=payload["path"],
            full_path=payload["full_path"],
            params=params,
            request_body_type=payload.get("request_body_type"),
            request_body_schema=payload.get("request_body_schema"),
            source_file=payload.get("source_file", ""),
            auth_required=payload.get("auth_required", True),
            skip_reason=payload.get("skip_reason"),
        )
