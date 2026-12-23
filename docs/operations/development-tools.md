# Development tool installation instructions

These instructions identify required tools; they do not install anything. Use official installers and review selected workloads before proceeding.

## Windows native agent

1. Download Visual Studio Build Tools from [Visual Studio downloads](https://visualstudio.microsoft.com/downloads/).
2. Select **Desktop development with C++**. Ensure the MSVC x64/x86 build tools and a Windows 10/11 SDK are selected.
3. Install CMake 3.24 or newer from [CMake downloads](https://cmake.org/download/) if it was not included in the selected Visual Studio components.
4. Open a Visual Studio Developer PowerShell and verify `cl`, `cmake`, and the Windows SDK are available.
5. The current Phase 1 target does not require a WDK. If a later approved kernel phase proceeds, follow Microsoft’s [Windows Driver Kit installation guide](https://learn.microsoft.com/windows-hardware/drivers/download-the-wdk) in an isolated lab.

MinGW is not the supported replacement for MSVC/Windows SDK in this project.

## Backend and database

Python 3.12.6 is already present on the audited machine. Create a virtual environment and install the backend development extra only when dependency installation is approved. Install PostgreSQL from the [official PostgreSQL downloads](https://www.postgresql.org/download/windows/) and configure a local `SENTINEL_DATABASE_URL`; do not use the example password outside a disposable local setup.

## Frontend

Node.js 24.18.0 and npm 11.16.0 are present. The selected Vite 8 line requires Node.js 20.19+ or 22.12+; this installed Node version satisfies that documented requirement. [Vite setup documentation](https://vite.dev/guide/)

## Kali Linux

For later Linux/eBPF work, use a suitable Kali VM with a supported kernel, matching headers/BTF, Clang/LLVM, libbpf/bpftool tooling, and only the capabilities required by the selected program. This Windows audit did not inspect the VM or install packages in it.
