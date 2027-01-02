#include "process_monitor.hpp"

#include <evntrace.h>
#include <objbase.h>
#include <tdh.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <climits>
#include <cstring>
#include <cstdio>
#include <iterator>
#include <sstream>
#include <stdexcept>
#include <thread>
#include <utility>
#include <vector>

namespace sentinel::windows {
namespace {

constexpr GUID kKernelProcessProvider{0x22fb2cd6, 0x0e7b, 0x422b, {0xa0, 0xc7, 0x2f, 0xad, 0x1f, 0xd0, 0xe7, 0x16}};

std::string utc_now() {
    SYSTEMTIME value{};
    GetSystemTime(&value);
    char output[32]{};
    std::snprintf(output, sizeof(output), "%04u-%02u-%02uT%02u:%02u:%02u.%03uZ",
                  static_cast<unsigned int>(value.wYear), static_cast<unsigned int>(value.wMonth),
                  static_cast<unsigned int>(value.wDay), static_cast<unsigned int>(value.wHour),
                  static_cast<unsigned int>(value.wMinute), static_cast<unsigned int>(value.wSecond),
                  static_cast<unsigned int>(value.wMilliseconds));
    return output;
}

std::string etw_utc_time(const LARGE_INTEGER& stamp) {
    FILETIME file_time{static_cast<DWORD>(stamp.LowPart), static_cast<DWORD>(stamp.HighPart)};
    SYSTEMTIME value{};
    if (!FileTimeToSystemTime(&file_time, &value)) return utc_now();
    const ULONGLONG ticks = (static_cast<ULONGLONG>(file_time.dwHighDateTime) << 32) | file_time.dwLowDateTime;
    const unsigned int submillisecond = static_cast<unsigned int>(ticks % 10000000ULL) % 10000U;
    char output[40]{};
    std::snprintf(output, sizeof(output), "%04u-%02u-%02uT%02u:%02u:%02u.%03u%04uZ",
                  static_cast<unsigned int>(value.wYear), static_cast<unsigned int>(value.wMonth),
                  static_cast<unsigned int>(value.wDay), static_cast<unsigned int>(value.wHour),
                  static_cast<unsigned int>(value.wMinute), static_cast<unsigned int>(value.wSecond),
                  static_cast<unsigned int>(value.wMilliseconds), submillisecond);
    return output;
}

std::string narrow(const wchar_t* input) {
    if (input == nullptr || *input == L'\0') return {};
    const int size = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, input, -1, nullptr, 0, nullptr, nullptr);
    if (size <= 1) return {};
    std::string output(static_cast<std::size_t>(size), '\0');
    WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, input, -1, output.data(), size, nullptr, nullptr);
    output.resize(static_cast<std::size_t>(size - 1));
    return output;
}

std::string new_uuid() {
    GUID guid{};
    if (CoCreateGuid(&guid) != S_OK) return {};
    wchar_t buffer[40]{};
    if (StringFromGUID2(guid, buffer, static_cast<int>(std::size(buffer))) == 0) return {};
    std::string result = narrow(buffer);
    if (result.size() == 38) result = result.substr(1, 36);
    for (char& ch : result) if (ch >= 'A' && ch <= 'F') ch = static_cast<char>(ch - 'A' + 'a');
    return result;
}

bool read_property(EVENT_RECORD* record, const wchar_t* name, std::vector<BYTE>& output) {
    PROPERTY_DATA_DESCRIPTOR descriptor{};
    descriptor.PropertyName = reinterpret_cast<ULONGLONG>(name);
    descriptor.ArrayIndex = ULONG_MAX;
    ULONG bytes = 0;
    if (TdhGetPropertySize(record, 0, nullptr, 1, &descriptor, &bytes) != ERROR_SUCCESS || bytes == 0 || bytes > 65536) return false;
    output.resize(bytes);
    return TdhGetProperty(record, 0, nullptr, 1, &descriptor, bytes, output.data()) == ERROR_SUCCESS;
}

std::optional<std::uint32_t> read_u32(EVENT_RECORD* record, const wchar_t* name) {
    std::vector<BYTE> bytes;
    if (!read_property(record, name, bytes) || bytes.size() < sizeof(std::uint32_t)) return std::nullopt;
    std::uint32_t value{};
    std::memcpy(&value, bytes.data(), sizeof(value));
    return value;
}

std::optional<std::uint64_t> read_u64(EVENT_RECORD* record, const wchar_t* name) {
    std::vector<BYTE> bytes;
    if (!read_property(record, name, bytes) || bytes.size() < sizeof(std::uint64_t)) return std::nullopt;
    std::uint64_t value{};
    std::memcpy(&value, bytes.data(), sizeof(value));
    return value;
}

std::string read_image_name(EVENT_RECORD* record) {
    std::vector<BYTE> bytes;
    if (!read_property(record, L"ImageName", bytes) && !read_property(record, L"ImageFileName", bytes)) return {};
    if (record->EventHeader.EventDescriptor.Version >= 2) {
        if (bytes.size() < sizeof(wchar_t) || bytes.size() % sizeof(wchar_t) != 0) return {};
        return narrow(reinterpret_cast<const wchar_t*>(bytes.data()));
    }
    const auto* chars = reinterpret_cast<const char*>(bytes.data());
    const auto end = std::find(chars, chars + bytes.size(), '\0');
    const int wide_size = MultiByteToWideChar(CP_ACP, 0, chars, static_cast<int>(end - chars), nullptr, 0);
    if (wide_size <= 0) return {};
    std::wstring wide(static_cast<std::size_t>(wide_size), L'\0');
    MultiByteToWideChar(CP_ACP, 0, chars, static_cast<int>(end - chars), wide.data(), wide_size);
    const int utf8_size = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, wide.data(), wide_size, nullptr, 0, nullptr, nullptr);
    if (utf8_size <= 0) return {};
    std::string utf8(static_cast<std::size_t>(utf8_size), '\0');
    WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, wide.data(), wide_size, utf8.data(), utf8_size, nullptr, nullptr);
    return utf8;
}

}  // namespace

std::optional<ProcessRecord> parse_process_event(std::uint16_t event_id, std::uint32_t pid,
    std::optional<std::uint32_t> parent_pid, std::string image_path, std::string timestamp,
    std::string source_process_identity) {
    if ((event_id != 1 && event_id != 2) || pid == 0 || timestamp.empty()) return std::nullopt;
    ProcessRecord result;
    result.started = event_id == 1;
    result.pid = pid;
    result.parent_pid = result.started ? parent_pid : std::nullopt;
    result.image_path = std::move(image_path);
    result.timestamp = std::move(timestamp);
    result.identity = std::move(source_process_identity);
    if (result.identity.empty() && result.started) result.identity = std::to_string(pid) + "@" + result.timestamp;
    return result;
}

std::string ProcessTelemetry::serialize(const events::Endpoint& endpoint) const {
    if (endpoint.endpoint_id != endpoint_id_) throw std::invalid_argument("telemetry endpoint does not match event endpoint");
    std::ostringstream payload;
    payload << "{\"action\":\"" << (process.started ? "start" : "stop") << "\",\"pid\":" << process.pid;
    if (process.parent_pid) payload << ",\"parent_pid\":" << *process.parent_pid;
    if (!process.image_path.empty()) {
        // Reuse the contract serializer's escaping by encoding this as a simple event string
        // through a local JSON string encoder.
        payload << ",\"image_path\":\"";
        for (const unsigned char ch : process.image_path) {
            switch (ch) {
                case '"': payload << "\\\""; break;
                case '\\': payload << "\\\\"; break;
                case '\n': payload << "\\n"; break;
                case '\r': payload << "\\r"; break;
                case '\t': payload << "\\t"; break;
                default: if (ch >= 0x20) payload << static_cast<char>(ch);
            }
        }
        payload << '"';
    }
    payload << '}';
    events::EventEnvelope envelope{event_id, events::EventType::Process, process.timestamp,
        endpoint, events::Source{"windows-process-etw", "1.0", collection_source}, payload.str()};
    return events::serialize_event(envelope);
}

struct WindowsEtwProcessSource::Impl {
    Sink sink;
    ErrorSink error_sink;
    TRACEHANDLE session{};
    TRACEHANDLE consumer{INVALID_PROCESSTRACE_HANDLE};
    std::wstring session_name;
    std::vector<BYTE> properties;
    std::thread consumer_thread;
    std::atomic<bool> stopping{false};
    std::mutex handle_mutex;
    mutable std::mutex session_mutex;
    std::mutex error_sink_mutex;

    void report_error(std::string message) {
        ErrorSink callback;
        {
            std::lock_guard lock(error_sink_mutex);
            callback = error_sink;
        }
        if (callback) callback(std::move(message));
    }

    static VOID WINAPI callback(EVENT_RECORD* record) {
        auto* self = static_cast<Impl*>(record->UserContext);
        if (self == nullptr || !self->sink || !IsEqualGUID(record->EventHeader.ProviderId, kKernelProcessProvider)) return;
        const auto id = record->EventHeader.EventDescriptor.Id;
        if (id != 1 && id != 2) return;
        auto pid = read_u32(record, L"ProcessID");
        if (!pid || *pid == 0) {
            self->report_error("malformed Kernel-Process ETW record without a process ID");
            return;
        }
        auto parent = id == 1 ? read_u32(record, L"ParentProcessID") : std::nullopt;
        std::string image = read_image_name(record);
        auto sequence = read_u64(record, L"ProcessSequenceNumber");
        if (!sequence) sequence = read_u64(record, L"CreateTime");
        std::string process_identity = sequence ? std::to_string(*pid) + "#" + std::to_string(*sequence) : std::string{};
        auto parsed = parse_process_event(id, *pid, parent, std::move(image),
            etw_utc_time(record->EventHeader.TimeStamp), std::move(process_identity));
        if (parsed) self->sink(std::move(*parsed));
    }

};

WindowsEtwProcessSource::WindowsEtwProcessSource() : impl_(std::make_unique<Impl>()) {}
WindowsEtwProcessSource::~WindowsEtwProcessSource() { stop(); }

bool WindowsEtwProcessSource::start(Sink sink, ErrorSink error_sink, std::string& error) {
    if (!sink || impl_->session != 0 || impl_->consumer_thread.joinable()) { error = "ETW source already started or sink missing"; return false; }
    GUID unique{};
    if (CoCreateGuid(&unique) != S_OK) { error = "unable to create ETW session name"; return false; }
    wchar_t suffix[40]{};
    StringFromGUID2(unique, suffix, static_cast<int>(std::size(suffix)));
    impl_->session_name = L"SENTINEL-X-Process-" + std::wstring(suffix);
    constexpr ULONG props_size = static_cast<ULONG>(sizeof(EVENT_TRACE_PROPERTIES) + 1024U);
    impl_->properties.assign(props_size, 0);
    auto* props = reinterpret_cast<EVENT_TRACE_PROPERTIES*>(impl_->properties.data());
    props->Wnode.BufferSize = props_size;
    props->Wnode.Guid = unique;
    props->Wnode.ClientContext = 2;
    props->Wnode.Flags = WNODE_FLAG_TRACED_GUID;
    props->BufferSize = 64;
    props->MinimumBuffers = 4;
    props->MaximumBuffers = 16;
    props->LogFileMode = EVENT_TRACE_REAL_TIME_MODE;
    props->LoggerNameOffset = sizeof(EVENT_TRACE_PROPERTIES);
    ULONG status = StartTraceW(&impl_->session, impl_->session_name.c_str(), props);
    if (status != ERROR_SUCCESS) { impl_->session = 0; error = "StartTraceW failed (ETW session privilege or conflict)"; return false; }
    status = EnableTraceEx2(impl_->session, &kKernelProcessProvider, EVENT_CONTROL_CODE_ENABLE_PROVIDER,
        TRACE_LEVEL_INFORMATION, 0, 0, 0, nullptr);
    if (status != ERROR_SUCCESS) { error = "EnableTraceEx2 failed for Kernel-Process"; stop(); return false; }

    impl_->sink = std::move(sink);
    {
        std::lock_guard error_lock(impl_->error_sink_mutex);
        impl_->error_sink = std::move(error_sink);
    }
    EVENT_TRACE_LOGFILEW logfile{};
    logfile.LoggerName = impl_->session_name.data();
    logfile.ProcessTraceMode = PROCESS_TRACE_MODE_REAL_TIME | PROCESS_TRACE_MODE_EVENT_RECORD;
    logfile.EventRecordCallback = &Impl::callback;
    logfile.Context = impl_.get();
    impl_->consumer = OpenTraceW(&logfile);
    if (impl_->consumer == INVALID_PROCESSTRACE_HANDLE) { error = "OpenTraceW failed for process session"; stop(); return false; }
    impl_->stopping.store(false);
    impl_->consumer_thread = std::thread([self = impl_.get()] {
        while (!self->stopping.load()) {
            TRACEHANDLE handle{};
            {
                std::lock_guard handle_lock(self->handle_mutex);
                if (self->stopping.load()) break;
                handle = self->consumer;
            }
            const ULONG result = ProcessTrace(&handle, 1, nullptr, nullptr);
            if (self->stopping.load()) break;
            self->report_error("ETW ProcessTrace interrupted (" + std::to_string(result) + "); attempting consumer recovery");
            std::lock_guard handle_lock(self->handle_mutex);
            if (self->stopping.load()) break;
            if (self->consumer != INVALID_PROCESSTRACE_HANDLE) (void)CloseTrace(self->consumer);
            EVENT_TRACE_LOGFILEW logfile{};
            logfile.LoggerName = self->session_name.data();
            logfile.ProcessTraceMode = PROCESS_TRACE_MODE_REAL_TIME | PROCESS_TRACE_MODE_EVENT_RECORD;
            logfile.EventRecordCallback = &Impl::callback;
            logfile.Context = self;
            self->consumer = OpenTraceW(&logfile);
            if (self->consumer == INVALID_PROCESSTRACE_HANDLE) {
                self->report_error("ETW consumer recovery failed");
                break;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(200));
        }
    });
    return true;
}

void WindowsEtwProcessSource::stop() noexcept {
    if (!impl_) return;
    impl_->stopping.store(true);
    {
        std::lock_guard session_lock(impl_->session_mutex);
        if (impl_->session != 0) {
            auto* props = reinterpret_cast<EVENT_TRACE_PROPERTIES*>(impl_->properties.data());
            (void)ControlTraceW(impl_->session, impl_->session_name.c_str(), props, EVENT_TRACE_CONTROL_STOP);
            impl_->session = 0;
        }
    }
    {
        std::lock_guard handle_lock(impl_->handle_mutex);
        if (impl_->consumer != INVALID_PROCESSTRACE_HANDLE) {
            (void)CloseTrace(impl_->consumer);
            impl_->consumer = INVALID_PROCESSTRACE_HANDLE;
        }
    }
    if (impl_->consumer_thread.joinable()) impl_->consumer_thread.join();
    impl_->sink = {};
    {
        std::lock_guard error_lock(impl_->error_sink_mutex);
        impl_->error_sink = {};
    }
}

EtwLossCounters WindowsEtwProcessSource::loss_counters() const {
    if (!impl_) return {};
    std::lock_guard session_lock(impl_->session_mutex);
    if (impl_->session == 0) return {};
    auto query = impl_->properties;
    auto* props = reinterpret_cast<EVENT_TRACE_PROPERTIES*>(query.data());
    const ULONG result = ControlTraceW(impl_->session, impl_->session_name.c_str(), props, EVENT_TRACE_CONTROL_QUERY);
    if (result != ERROR_SUCCESS) {
        impl_->report_error("ETW session loss-counter query failed (" + std::to_string(result) + ")");
        return {};
    }
    return {props->EventsLost,
        static_cast<std::uint64_t>(props->RealTimeBuffersLost) + props->LogBuffersLost};
}

ProcessMonitor::ProcessMonitor(ProcessEventSource& source, Logger& logger, std::size_t capacity)
    : source_(source), logger_(logger), capacity_(capacity) {
    if (capacity_ == 0) throw std::invalid_argument("process event buffer capacity must be positive");
}
ProcessMonitor::~ProcessMonitor() { stop(); }

bool ProcessMonitor::start(std::string endpoint_id) {
    std::lock_guard lock(mutex_);
    if (health_.running || endpoint_id.empty()) return false;
    endpoint_id_ = std::move(endpoint_id);
    std::string error;
    if (!source_.start([this](ProcessRecord record) { accept(std::move(record)); },
        [this](std::string message) {
            std::lock_guard error_lock(mutex_);
            ++health_.collection_errors;
            health_.last_error = std::move(message);
        }, error)) {
        ++health_.collection_errors;
        health_.last_error = std::move(error);
        logger_.write(LogLevel::Error, "process collector failed to start");
        return false;
    }
    health_.running = true;
    health_.last_error.clear();
    return true;
}

void ProcessMonitor::stop() noexcept {
    const EtwLossCounters losses = source_.loss_counters();
    bool was_running = false;
    {
        std::lock_guard lock(mutex_);
        was_running = health_.running;
        health_.running = false;
        health_.etw_events_lost = std::max(health_.etw_events_lost, losses.events_lost);
        health_.etw_buffers_lost = std::max(health_.etw_buffers_lost, losses.buffers_lost);
    }
    if (was_running) source_.stop();
}

std::optional<ProcessTelemetry> ProcessMonitor::pop() {
    std::lock_guard lock(mutex_);
    if (queue_.empty()) return std::nullopt;
    auto result = std::move(queue_.front());
    queue_.pop_front();
    health_.buffered_events = queue_.size();
    return result;
}

CollectorHealth ProcessMonitor::health() const {
    const EtwLossCounters losses = source_.loss_counters();
    std::lock_guard lock(mutex_);
    CollectorHealth result = health_;
    result.etw_events_lost = std::max(result.etw_events_lost, losses.events_lost);
    result.etw_buffers_lost = std::max(result.etw_buffers_lost, losses.buffers_lost);
    return result;
}

void ProcessMonitor::report_handoff_failure() noexcept {
    std::lock_guard lock(mutex_);
    ++health_.events_dropped;
    ++health_.collection_errors;
    health_.last_error = "local telemetry handoff failed";
}

void ProcessMonitor::accept(ProcessRecord record) {
    std::lock_guard lock(mutex_);
    ++health_.events_seen;
    if (record.pid == 0 || record.timestamp.empty()) {
        ++health_.collection_errors;
        health_.last_error = "malformed ETW process event";
        return;
    }
    std::string dedup_key = std::to_string(record.pid) + ":" + (record.started ? "start:" : "stop:") + record.timestamp;
    if (seen_.contains(dedup_key)) return;
    seen_[dedup_key] = true;
    seen_order_.push_back(dedup_key);
    if (seen_order_.size() > 8192) { seen_.erase(seen_order_.front()); seen_order_.pop_front(); }

    if (record.started) {
        if (record.identity.empty()) record.identity = std::to_string(record.pid) + "@" + record.timestamp;
        if (record.parent_pid) {
            const auto parent = active_.find(*record.parent_pid);
            if (parent != active_.end()) record.parent_identity = parent->second.identity;
        }
        if (!ended_.contains(record.identity)) active_[record.pid] = record;
    } else {
        const auto active = active_.find(record.pid);
        if (active != active_.end() && (record.identity.empty() || active->second.identity == record.identity)) {
            record.identity = active->second.identity;
            record.parent_pid = active->second.parent_pid;
            record.parent_identity = active->second.parent_identity;
            if (record.image_path.empty()) record.image_path = active->second.image_path;
            active_.erase(active);
        } else {
            // Preserve an ETW sequence key to reconcile an out-of-order start later.
            if (record.identity.empty()) record.identity = std::to_string(record.pid) + "@unknown:" + record.timestamp;
            else if (ended_.insert(record.identity).second) {
                ended_order_.push_back(record.identity);
                if (ended_order_.size() > 8192) { ended_.erase(ended_order_.front()); ended_order_.pop_front(); }
            }
        }
    }
    if (queue_.size() >= capacity_) {
        ++health_.events_dropped;
        health_.last_error = "process event buffer is full";
        logger_.write(LogLevel::Warning, "process event dropped because bounded buffer is full");
        return;
    }
    std::string event_id = new_uuid();
    if (event_id.empty()) {
        ++health_.collection_errors;
        health_.last_error = "unable to create process event identifier";
        return;
    }
    queue_.push_back(ProcessTelemetry{std::move(event_id), "process", endpoint_id_, std::move(record)});
    ++health_.events_queued;
    health_.buffered_events = queue_.size();
}

}  // namespace sentinel::windows
