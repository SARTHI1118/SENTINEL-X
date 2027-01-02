# Telemetry coverage matrix

| Area | Initial planned Windows user-mode sources | Status and limits |
|---|---|---|
| Process start/stop and parent-child | `Microsoft-Windows-Kernel-Process` ETW provider through a real-time user-mode session | Implemented in the native Windows agent behind `collection_enabled`; PID/parent/image and UTC event time are queued in memory. Provider permission, buffer loss, and events before collector startup limit coverage; Windows integration validation is pending. |
| Process metadata | Supported process APIs | Not implemented; access restrictions and process exit races apply |
| Windows security events | Windows Event Log where configured | Not implemented; depends on event source and audit policy |
| File/registry activity | Evaluate supported ETW providers and Windows APIs | Not implemented; no comprehensive coverage claim; no minifilter in Phase 1 |
| Network connection visibility | Evaluate supported Windows sources | Not implemented; no WFP callout/driver in Phase 1 |
| Linux process/file/network | Linux Audit and selected eBPF; procfs fallback as appropriate | Future phase; kernel, BTF, privileges, and distribution dependent |
| Kernel-level visibility | OS-specific later integrations | Not implemented; user-mode collection is not kernel visibility |
| Memory analysis | Authorized acquisition and Volatility 3 workflow | Not implemented; separate evidence process |

Update this matrix only from tested results, recording OS build, source, configuration, known losses, and validation evidence.
