#pragma once

#include "event_contract.hpp"
#include "logger.hpp"

#include <Windows.h>

#include <cstddef>
#include <cstdint>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <unordered_map>
#include <unordered_set>

namespace sentinel::windows {

struct ProcessRecord {
    bool started{};
    std::uint32_t pid{};
    std::optional<std::uint32_t> parent_pid;
    std::string image_path;
    std::string timestamp;
    // Source timestamp for starts; preserved on stops to disambiguate PID reuse.
    std::string identity;
    std::string parent_identity;
};

struct ProcessTelemetry {
    std::string event_id;
    std::string event_type{"process"};
    std::string endpoint_id;
    ProcessRecord process;
    std::string collection_source{"etw:Microsoft-Windows-Kernel-Process"};
    std::string collection_status{"collected"};
    [[nodiscard]] std::string serialize(const events::Endpoint& endpoint) const;
};

struct CollectorHealth {
    bool running{};
    std::uint64_t events_seen{};
    std::uint64_t events_queued{};
    std::uint64_t events_dropped{};
    std::uint64_t collection_errors{};
    std::uint64_t etw_events_lost{};
    std::uint64_t etw_buffers_lost{};
    std::size_t buffered_events{};
    std::string last_error;
};

struct EtwLossCounters {
    std::uint64_t events_lost{};
    std::uint64_t buffers_lost{};
};

class ProcessEventSource {
public:
    using Sink = std::function<void(ProcessRecord)>;
    using ErrorSink = std::function<void(std::string)>;
    virtual ~ProcessEventSource() = default;
    virtual bool start(Sink sink, ErrorSink error_sink, std::string& error) = 0;
    virtual void stop() noexcept = 0;
    [[nodiscard]] virtual EtwLossCounters loss_counters() const { return {}; }
};

class WindowsEtwProcessSource final : public ProcessEventSource {
public:
    WindowsEtwProcessSource();
    ~WindowsEtwProcessSource() override;
    bool start(Sink sink, ErrorSink error_sink, std::string& error) override;
    void stop() noexcept override;
    [[nodiscard]] EtwLossCounters loss_counters() const override;
private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

class ProcessMonitor {
public:
    ProcessMonitor(ProcessEventSource& source, Logger& logger, std::size_t capacity = 4096);
    ~ProcessMonitor();
    ProcessMonitor(const ProcessMonitor&) = delete;
    ProcessMonitor& operator=(const ProcessMonitor&) = delete;

    [[nodiscard]] bool start(std::string endpoint_id);
    void stop() noexcept;
    [[nodiscard]] std::optional<ProcessTelemetry> pop();
    [[nodiscard]] CollectorHealth health() const;
    void report_handoff_failure() noexcept;

private:
    void accept(ProcessRecord record);
    ProcessEventSource& source_;
    Logger& logger_;
    const std::size_t capacity_;
    std::string endpoint_id_;
    mutable std::mutex mutex_;
    std::deque<ProcessTelemetry> queue_;
    std::unordered_map<std::uint32_t, ProcessRecord> active_;
    std::unordered_map<std::string, bool> seen_;
    std::deque<std::string> seen_order_;
    std::unordered_set<std::string> ended_;
    std::deque<std::string> ended_order_;
    CollectorHealth health_;
};

// Parses the stable fields required from a Kernel-Process event (IDs 1=start, 2=stop).
[[nodiscard]] std::optional<ProcessRecord> parse_process_event(
    std::uint16_t event_id, std::uint32_t pid,
    std::optional<std::uint32_t> parent_pid,
    std::string image_path, std::string utc_timestamp,
    std::string source_process_identity = {});

}  // namespace sentinel::windows
