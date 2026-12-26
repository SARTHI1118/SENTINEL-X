"""Runtime validation against the repository's authoritative event JSON Schemas."""

import json
from pathlib import Path
from typing import Any

from jsonschema import Draft202012Validator, FormatChecker
from jsonschema.exceptions import SchemaError
from referencing import Registry, Resource

SCHEMA_DIRECTORY = Path(__file__).resolve().parents[3] / "schemas" / "events"
EVENT_SCHEMA_FILES = {
    "process": "process-event.schema.json",
    "file": "file-event.schema.json",
    "network": "network-event.schema.json",
    "authentication": "authentication-event.schema.json",
    "detection": "detection-event.schema.json",
}


class EventContractError(ValueError):
    """An event is unsupported or does not satisfy the shared JSON Schema contract."""


class EventSchemaRegistry:
    """Load and validate the versioned event schemas without maintaining model copies."""

    def __init__(self, schema_directory: Path = SCHEMA_DIRECTORY) -> None:
        self.schema_directory = schema_directory
        self.schemas = self._load_schemas()
        self.registry = Registry().with_resources(
            (schema["$id"], Resource.from_contents(schema)) for schema in self.schemas.values()
        )
        self.common_validator = self._make_validator(self.schemas["common-event.schema.json"])
        self.event_validators = {
            event_type: self._make_validator(self.schemas[schema_name])
            for event_type, schema_name in EVENT_SCHEMA_FILES.items()
        }

    def _load_schemas(self) -> dict[str, dict[str, Any]]:
        schemas: dict[str, dict[str, Any]] = {}
        for schema_path in sorted(self.schema_directory.glob("*.schema.json")):
            try:
                schema = json.loads(schema_path.read_text(encoding="utf-8"))
            except (OSError, json.JSONDecodeError) as error:
                raise RuntimeError(f"Unable to read event schema {schema_path.name}") from error
            if not isinstance(schema, dict):
                raise RuntimeError(f"Event schema {schema_path.name} must be a JSON object")
            try:
                Draft202012Validator.check_schema(schema)
            except SchemaError as error:
                raise RuntimeError(f"Invalid JSON Schema in {schema_path.name}") from error
            schemas[schema_path.name] = schema

        expected = {"common-event.schema.json", *EVENT_SCHEMA_FILES.values()}
        missing = expected.difference(schemas)
        if missing:
            raise RuntimeError(f"Required event schemas are missing: {', '.join(sorted(missing))}")
        return schemas

    def _make_validator(self, schema: dict[str, Any]) -> Draft202012Validator:
        return Draft202012Validator(
            schema,
            registry=self.registry,
            format_checker=FormatChecker(),
        )

    def validate_envelope(self, event: Any) -> None:
        """Validate only the common envelope, useful for contract-level checks."""

        self._validate(self.common_validator, event)

    def validate(self, event: Any) -> None:
        """Validate an event envelope and its matching event-specific payload."""

        if not isinstance(event, dict):
            raise EventContractError("Event must be a JSON object")
        event_type = event.get("event_type")
        validator = self.event_validators.get(event_type) if isinstance(event_type, str) else None
        if validator is None:
            self._validate(self.common_validator, event)
            raise EventContractError("Event type is unsupported")
        self._validate(validator, event)

    @staticmethod
    def _validate(validator: Draft202012Validator, event: Any) -> None:
        errors = sorted(
            validator.iter_errors(event),
            key=lambda error: (
                tuple(str(part) for part in error.absolute_path),
                error.validator or "",
            ),
        )
        if errors:
            violations = []
            for error in errors:
                path = "$" + "".join(
                    f".{part}" if isinstance(part, str) else f"[{part}]"
                    for part in error.absolute_path
                )
                violations.append(f"{path} ({error.validator})")
            raise EventContractError("Event contract violations: " + "; ".join(violations))
