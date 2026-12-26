"""Positive and negative contract tests for the authoritative event schemas."""

import json
from pathlib import Path

import pytest

from app.ingest.validator import EventContractError, EventSchemaRegistry

FIXTURE_DIRECTORY = Path(__file__).resolve().parents[2] / "schemas" / "events" / "fixtures"
VALID_FIXTURES = sorted((FIXTURE_DIRECTORY / "valid").glob("*.json"))
INVALID_FIXTURES = sorted((FIXTURE_DIRECTORY / "invalid").glob("*.json"))
EXPECTED_VIOLATIONS = {
    "common.missing-event-id.json": "required",
    "common.timestamp-wrong-type.json": "type",
    "common.timestamp-invalid-format.json": "format",
    "common.event-id-invalid-format.json": "format",
    "common.unsupported-schema-version.json": "const",
    "common.unsupported-event-type.json": "enum",
    "common.endpoint-unknown-property.json": "additionalProperties",
}


def fixture_event(path: Path) -> dict:
    return json.loads(path.read_text(encoding="utf-8"))


@pytest.fixture(scope="module")
def schema_registry() -> EventSchemaRegistry:
    return EventSchemaRegistry()


def test_all_expected_schemas_are_loaded_and_checked(schema_registry: EventSchemaRegistry) -> None:
    assert set(schema_registry.event_validators) == {
        "process",
        "file",
        "network",
        "authentication",
        "detection",
    }
    assert "common-event.schema.json" in schema_registry.schemas


def test_invalid_schema_definition_is_reported(tmp_path: Path) -> None:
    (tmp_path / "common-event.schema.json").write_text(
        json.dumps(
            {
                "$schema": "https://json-schema.org/draft/2020-12/schema",
                "$id": "https://sentinel-x.local/invalid.schema.json",
                "type": "not-a-json-schema-type",
            }
        ),
        encoding="utf-8",
    )

    with pytest.raises(RuntimeError, match="Invalid JSON Schema in common-event.schema.json"):
        EventSchemaRegistry(schema_directory=tmp_path)


@pytest.mark.parametrize("fixture_path", VALID_FIXTURES, ids=lambda path: path.name)
def test_valid_fixtures_pass(schema_registry: EventSchemaRegistry, fixture_path: Path) -> None:
    event = fixture_event(fixture_path)
    if fixture_path.name.startswith("common."):
        schema_registry.validate_envelope(event)
    else:
        schema_registry.validate(event)


@pytest.mark.parametrize("fixture_path", INVALID_FIXTURES, ids=lambda path: path.name)
def test_invalid_fixtures_fail_for_expected_reason(
    schema_registry: EventSchemaRegistry,
    fixture_path: Path,
) -> None:
    event = fixture_event(fixture_path)
    expected = EXPECTED_VIOLATIONS.get(fixture_path.name)
    validator = (
        schema_registry.common_validator if fixture_path.name.startswith("common.") else None
    )
    if validator is None:
        with pytest.raises(EventContractError) as raised:
            schema_registry.validate(event)
        expected = expected or (
            "enum"
            if ".unsupported-event-type.json" in fixture_path.name
            else "required"
            if ".missing-required-" in fixture_path.name
            else "type"
        )
        assert f"({expected})" in str(raised.value), str(raised.value)
        return

    with pytest.raises(EventContractError) as raised:
        schema_registry.validate_envelope(event)
    assert expected is not None
    assert f"({expected})" in str(raised.value), str(raised.value)


def test_unknown_top_level_properties_are_accepted(schema_registry: EventSchemaRegistry) -> None:
    event = fixture_event(FIXTURE_DIRECTORY / "valid" / "common.unknown-root-property-allowed.json")

    schema_registry.validate_envelope(event)
