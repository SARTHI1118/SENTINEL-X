# Windows agent

The approved Windows implementation is the native C++ project in [`native/`](native/). The earlier `sentinel_windows/` Python files are empty scaffold placeholders and are not an endpoint runtime. Python is not required on Windows. The native executable provides validated local configuration, persisted endpoint identity, structured logs, process lifecycle, and in-process health state. It does not collect telemetry, communicate with the backend, authenticate, or install/register a service. See [`native/README.md`](native/README.md) for configuration and build instructions.
