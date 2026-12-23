"""Validate the authoritative event JSON Schemas without creating copies."""

import json
from pathlib import Path

from jsonschema import Draft202012Validator, FormatChecker
from referencing import Registry, Resource

SCHEMA_DIRECTORY = Path(__file__).resolve().parents[2] / "schemas" / "events"


def load_event_schemas() -> dict[str, dict]:
    return {
        path.name: json.loads(path.read_text(encoding="utf-8"))
        for path in SCHEMA_DIRECTORY.glob("*.schema.json")
    }


def test_all_event_schemas_are_valid_and_local_references_resolve() -> None:
    schemas = load_event_schemas()
    registry = Registry().with_resources(
        (schema["$id"], Resource.from_contents(schema)) for schema in schemas.values()
    )

    assert len(schemas) == 6
    for schema in schemas.values():
        Draft202012Validator.check_schema(schema)
        validator = Draft202012Validator(schema, registry=registry, format_checker=FormatChecker())
        if schema["title"] == "SENTINEL-X Process Event":
            validator.validate(
                {
                    "schema_version": "1.0.0",
                    "event_id": "f47ac10b-58cc-4372-a567-0e02b2c3d479",
                    "event_type": "process",
                    "timestamp": "2026-12-23T00:00:00Z",
                    "endpoint": {
                        "endpoint_id": "lab-win-01",
                        "hostname": "lab-win-01",
                        "platform": "windows",
                    },
                    "source": {"name": "schema-fixture", "platform_source": "fixture"},
                    "process": {"action": "start", "pid": 1200},
                },
            )
