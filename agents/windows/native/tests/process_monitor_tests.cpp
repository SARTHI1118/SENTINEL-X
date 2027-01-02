#include "process_monitor.hpp"

#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>

namespace {
using namespace sentinel::windows;
void require(bool value, const char* message) { if (!value) throw std::runtime_error(message); }

class MockSource final : public ProcessEventSource {
public:
    bool start(Sink value, ErrorSink errors, std::string& error) override {
        if (fail_start) { error = "mock startup failure"; return false; }
        if (running) return false;
        running = true; sink = std::move(value); error_sink = std::move(errors); return true;
    }
    void stop() noexcept override { running = false; stopped = true; }
    EtwLossCounters loss_counters() const override { return losses; }
    void emit(ProcessRecord event) { if (running) sink(std::move(event)); }
    Sink sink;
    ErrorSink error_sink;
    bool running{};
    bool stopped{};
    bool fail_start{};
    EtwLossCounters losses{};
};

void test_start_and_stop_parsing() {
    auto start = parse_process_event(1, 71, 9, "C:\\lab\\child.exe", "2027-01-02T10:20:30.123Z");
    require(start && start->started && start->pid == 71 && start->parent_pid == 9, "start event fields were not parsed");
    auto sequence_start = parse_process_event(1, 71, 9, "C:\\lab\\child.exe", "2027-01-02T10:20:30.123Z", "71#98");
    auto sequence_stop = parse_process_event(2, 71, {}, {}, "2027-01-02T10:20:31.123Z", "71#98");
    require(sequence_start && sequence_stop && sequence_start->identity == sequence_stop->identity, "stable ETW process sequence identity was not retained");
    require(start->image_path == "C:\\lab\\child.exe", "executable path was not retained");
    auto stop = parse_process_event(2, 71, std::nullopt, {}, "2027-01-02T10:20:31.123Z");
    require(stop && !stop->started && stop->pid == 71, "stop event fields were not parsed");
    require(!parse_process_event(99, 71, {}, {}, "2027-01-02T10:20:30Z"), "unknown event was accepted");
    require(!parse_process_event(1, 0, {}, {}, "2027-01-02T10:20:30Z"), "zero PID was accepted");
    require(!parse_process_event(1, 71, {}, {}, ""), "missing timestamp was accepted");
    auto malformed_time = parse_process_event(1, 71, {}, {}, "not-a-date");
    require(malformed_time.has_value(), "normalizer rejected before contract validation");
    bool rejected = false;
    try {
        ProcessTelemetry{"f47ac10b-58cc-4372-a567-0e02b2c3d479", "process", "agent-7", *malformed_time}
            .serialize({"agent-7", "lab-win", sentinel::events::Platform::Windows, {}});
    } catch (const std::invalid_argument&) { rejected = true; }
    require(rejected, "malformed timestamp escaped event contract validation");
}

void test_relationship_pid_reuse_dedup_and_serialization() {
    MockSource source;
    Logger logger(LogLevel::Error);
    ProcessMonitor monitor(source, logger, 8);
    require(monitor.start("agent-7"), "mock collection did not start");
    source.emit(*parse_process_event(1, 7, {}, "C:\\parent.exe", "2027-01-02T09:59:00.001Z"));
    source.emit(*parse_process_event(1, 42, 7, "C:\\old.exe", "2027-01-02T10:00:00.001Z"));
    source.emit(*parse_process_event(1, 42, 7, "C:\\old.exe", "2027-01-02T10:00:00.001Z"));
    source.emit(*parse_process_event(2, 42, {}, {}, "2027-01-02T10:00:01.001Z"));
    source.emit(*parse_process_event(1, 42, 8, "C:\\new.exe", "2027-01-02T10:00:02.001Z"));
    source.emit(*parse_process_event(2, 42, {}, {}, "2027-01-02T10:00:03.001Z"));
    auto first = monitor.pop();
    auto child = monitor.pop();
    auto ended = monitor.pop();
    auto reused = monitor.pop();
    auto ended_reused = monitor.pop();
    require(first && first->process.pid == 7, "parent event missing");
    require(child && child->process.parent_pid == 7, "parent PID missing");
    require(child && !child->process.parent_identity.empty(), "parent process identity missing");
    require(ended && ended->process.image_path == "C:\\old.exe", "stop was not related to first process identity");
    require(reused && reused->process.parent_pid == 8, "PID reuse did not create a new relationship");
    require(ended_reused && ended_reused->process.image_path == "C:\\new.exe", "stop inherited stale PID identity");
    const auto json = reused->serialize({"agent-7", "lab-win", sentinel::events::Platform::Windows, {}});
    require(json.find("\"action\":\"start\"") != std::string::npos, "process telemetry action missing");
    require(json.find("\"parent_pid\":8") != std::string::npos, "serialized parent PID missing");
    require(json.find("command_line") == std::string::npos, "command line unexpectedly collected");
    require(monitor.health().events_queued == 5, "duplicate event was not suppressed");
    source.error_sink("mock ETW interruption");
    require(monitor.health().collection_errors == 1 && monitor.health().last_error == "mock ETW interruption", "collection interruption was not reported");
    source.emit(*parse_process_event(1, 13, {}, "recovered.exe", "2027-01-02T10:00:03Z"));
    require(monitor.pop().has_value(), "collector did not resume accepting events after recoverable interruption");
}

void test_buffer_limit_shutdown_and_start_failure() {
    MockSource source;
    Logger logger(LogLevel::Error);
    ProcessMonitor monitor(source, logger, 1);
    require(monitor.start("agent-7"), "collector failed to start");
    source.losses = {3, 2};
    source.emit(*parse_process_event(1, 10, {}, "one.exe", "2027-01-02T10:00:00Z"));
    source.emit(*parse_process_event(1, 11, {}, "two.exe", "2027-01-02T10:00:01Z"));
    require(monitor.health().events_dropped == 1 && monitor.health().buffered_events == 1, "bounded queue did not report overflow");
    require(monitor.health().etw_events_lost == 3 && monitor.health().etw_buffers_lost == 2, "ETW loss counters were not exposed");
    monitor.stop();
    require(source.stopped && !monitor.health().running, "collector did not shut down");
    require(monitor.health().etw_events_lost == 3 && monitor.health().etw_buffers_lost == 2, "ETW loss counters were not preserved through shutdown");
    source.emit(*parse_process_event(1, 12, {}, "three.exe", "2027-01-02T10:00:02Z"));
    require(monitor.health().events_seen == 2, "source emitted after shutdown");

    MockSource failing_source;
    failing_source.fail_start = true;
    ProcessMonitor failing(failing_source, logger);
    require(!failing.start("agent-7"), "failing source unexpectedly started");
    require(failing.health().collection_errors == 1 && failing.health().last_error == "mock startup failure", "startup failure was not exposed in health");
}

void test_out_of_order_stop_does_not_close_reused_pid() {
    MockSource source;
    Logger logger(LogLevel::Error);
    ProcessMonitor monitor(source, logger, 8);
    require(monitor.start("agent-7"), "collector failed to start");
    source.emit(*parse_process_event(2, 55, {}, "", "2027-01-02T11:00:02Z", "55#old"));
    source.emit(*parse_process_event(1, 55, {}, "new.exe", "2027-01-02T11:00:03Z", "55#new"));
    source.emit(*parse_process_event(2, 55, {}, "", "2027-01-02T11:00:04Z", "55#old"));
    auto early_stop = monitor.pop();
    auto new_start = monitor.pop();
    auto late_old_stop = monitor.pop();
    require(early_stop && new_start && late_old_stop, "out-of-order events were lost");
    require(new_start->process.identity == "55#new", "PID reuse changed new process identity");
    require(late_old_stop->process.identity == "55#old", "late termination attached to reused PID");
}

}  // namespace

int main() {
    try {
        test_start_and_stop_parsing();
        test_relationship_pid_reuse_dedup_and_serialization();
        test_buffer_limit_shutdown_and_start_failure();
        test_out_of_order_stop_does_not_close_reused_pid();
    } catch (const std::exception& error) {
        std::cerr << "Process monitor tests failed: " << error.what() << '\n';
        return 1;
    }
    std::cout << "Process monitor checks passed.\n";
    return 0;
}
