# Troubleshooting

- If backend imports fail, confirm Python 3.12+ and install the backend development extra when authorized.
- Readiness returns `503` when PostgreSQL settings are absent or the database is unavailable; the response intentionally omits connection details.
- Frontend commands require Node.js 20.19+ and installed npm dependencies.
- Native Windows configure fails outside Windows or without MSVC by design. Install the approved MSVC/SDK/CMake toolchain before attempting native builds.
- No ETW, event collection, Linux eBPF, or memory analysis troubleshooting applies yet because those capabilities are not implemented.
