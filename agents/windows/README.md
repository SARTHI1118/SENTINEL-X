# Windows agent

The approved Windows implementation is the native C++ project in [`native/`](native/). The earlier `sentinel_windows/` Python files are empty scaffold placeholders and are not an endpoint runtime. Python must not be required on Windows. The current native executable is only a build foundation: it does not collect telemetry, create a service, or manage ETW.
