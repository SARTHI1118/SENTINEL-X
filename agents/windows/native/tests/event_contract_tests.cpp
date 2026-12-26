#include "event_contract.hpp"

#include <array>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <tuple>

namespace {

using sentinel::events::Endpoint;
using sentinel::events::EventEnvelope;
using sentinel::events::EventType;
using sentinel::events::Platform;
using sentinel::events::Source;

[[nodiscard]] EventEnvelope valid_process_event() {
    return {
        "f47ac10b-58cc-4372-a567-0e02b2c3d479",
        EventType::Process,
        "2026-12-23T10:15:30Z",
        Endpoint{"lab-endpoint-01", "lab-win-01", Platform::Windows, "Windows 11 fixture"},
        Source{"contract-test", "1.0", "synthetic-fixture"},
        R"({"action":"start","pid":4201})",
    };
}

void require_contains(std::string_view value, std::string_view expected, std::string_view message) {
    if (value.find(expected) == std::string_view::npos) {
        throw std::runtime_error(std::string(message));
    }
}

template <typename Operation>
void require_invalid_argument(Operation operation, std::string_view message) {
    try {
        operation();
    } catch (const std::invalid_argument&) {
        return;
    }
    throw std::runtime_error(std::string(message));
}

void test_serialization_and_required_envelope_fields() {
    const std::string serialized = sentinel::events::serialize_event(valid_process_event());
    require_contains(serialized, "\"schema_version\":\"1.0.0\"", "schema version missing");
    require_contains(serialized, "\"event_id\":\"f47ac10b-58cc-4372-a567-0e02b2c3d479\"", "event ID missing");
    require_contains(serialized, "\"event_type\":\"process\"", "event type missing");
    require_contains(serialized, "\"timestamp\":\"2026-12-23T10:15:30Z\"", "timestamp missing");
    require_contains(serialized, "\"endpoint_id\":\"lab-endpoint-01\"", "endpoint ID missing");
    require_contains(serialized, "\"source\":{\"name\":\"contract-test\"", "source missing");
    require_contains(serialized, "\"process\":{\"action\":\"start\",\"pid\":4201}", "process payload missing");
}

void test_event_type_and_payload_key_stay_consistent() {
    constexpr std::array types{
        std::tuple{EventType::Process, "process", R"({"action":"start","pid":4201})"},
        std::tuple{EventType::File, "file", R"({"action":"modify","path":"C:/Lab/a.txt"})"},
        std::tuple{EventType::Network, "network", R"({"action":"connect","protocol":"tcp"})"},
        std::tuple{EventType::Authentication, "authentication", R"({"action":"success","account":"lab-user"})"},
        std::tuple{EventType::Detection, "detection", R"({"rule_id":"fixture.rule","rule_version":"1.0.0","title":"Fixture","severity":"low","source_event_ids":["f47ac10b-58cc-4372-a567-0e02b2c3d479"]})"},
    };
    for (const auto& [event_type, name, payload] : types) {
        EventEnvelope event = valid_process_event();
        event.event_type = event_type;
        event.payload_json = payload;
        const std::string serialized = sentinel::events::serialize_event(event);
        const std::string expected_type = "\"event_type\":\"" + std::string(name) + "\"";
        const std::string expected_payload = "\"" + std::string(name) + "\":{";
        require_contains(serialized, expected_type, "event type mapping is inconsistent");
        require_contains(serialized, expected_payload, "payload key does not match event type");
    }
}

void test_string_escaping_and_timestamp_representation() {
    EventEnvelope event = valid_process_event();
    event.endpoint.hostname = "lab\"win";
    event.timestamp = "2026-12-23T10:15:30.123+05:30";
    const std::string serialized = sentinel::events::serialize_event(event);
    require_contains(serialized, "\"hostname\":\"lab\\\"win\"", "JSON string was not escaped");
    require_contains(serialized, "2026-12-23T10:15:30.123+05:30", "RFC 3339 offset timestamp missing");
}

void test_required_fields_and_representations_are_checked() {
    EventEnvelope event = valid_process_event();
    event.event_id = "not-a-uuid";
    require_invalid_argument([&] { (void)sentinel::events::serialize_event(event); }, "invalid UUID was accepted");

    event = valid_process_event();
    event.timestamp = "yesterday";
    require_invalid_argument([&] { (void)sentinel::events::serialize_event(event); }, "invalid timestamp was accepted");

    event = valid_process_event();
    event.source.name.clear();
    require_invalid_argument([&] { (void)sentinel::events::serialize_event(event); }, "empty source was accepted");

    event = valid_process_event();
    event.endpoint.endpoint_id.clear();
    require_invalid_argument([&] { (void)sentinel::events::serialize_event(event); }, "empty endpoint ID was accepted");

    event = valid_process_event();
    event.endpoint.hostname.clear();
    require_invalid_argument([&] { (void)sentinel::events::serialize_event(event); }, "empty hostname was accepted");

    event = valid_process_event();
    event.payload_json = "[]";
    require_invalid_argument([&] { (void)sentinel::events::serialize_event(event); }, "non-object payload was accepted");
}

}  // namespace

int main() {
    try {
        test_serialization_and_required_envelope_fields();
        test_event_type_and_payload_key_stay_consistent();
        test_string_escaping_and_timestamp_representation();
        test_required_fields_and_representations_are_checked();
    } catch (const std::exception& error) {
        std::cerr << "Event contract conformance failure: " << error.what() << '\n';
        return 1;
    }
    std::cout << "Event contract conformance checks passed.\n";
    return 0;
}
