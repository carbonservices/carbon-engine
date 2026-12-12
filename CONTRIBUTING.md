# Contributing to Carbon Engine

Guidelines and technical standards for contributing to **Carbon Engine**.

## 1. Contribution Workflow

| Contribution Type | Required Action | Approval Channel |
|---|---|---|
| **New Features & Architectural Changes** | Open an issue describing use case, architecture, and design | Issue discussion & maintainer sign-off |
| **Schema & Taxonomy Modifications** | Propose changes to JSON schemas or BRSR taxonomy | Issue discussion before PR |
| **Bug Fixes & Security Hardening** | Submit PR directly with reproduction steps and test verification | GitHub Pull Request |
| **Documentation & Typo Fixes** | Submit PR directly | GitHub Pull Request |

### Core Principles
* **Discuss Before Coding**: Avoid wasted effort by aligning on architectural decisions in an issue before writing large PRs.
* **Air-Gapped Integrity**: Never introduce remote cloud telemetry or unsolicited outbound network requests.
* **User Data Location**: User models, SQLite database, and logs must strictly reside in `<Documents>/Carbon ESG/`.
* **Managed Execution**: Server must execute strictly under tray management or as a registered system service.

## 2. Engineering & Coding Standards

### C++20 Standards

| Area | Rule | Enforcement Pattern |
|---|---|---|
| **Resource Management** | Strict RAII for all lifetimes | No manual `new`/`delete`; use `std::unique_ptr` and `std::make_unique` |
| **External C Handles** | Wrap C API pointers safely | Wrap PDFium, Leptonica, and Tesseract handles in RAII structs with custom deleters |
| **Const-Correctness** | Default to immutable state | Mark variables, member functions, and parameters `const` whenever unmutated |
| **Type Passing** | Avoid unnecessary allocations | Pass non-trivial types by `const Type&`, `std::string_view`, or `std::span` |
| **Concurrency** | Asynchronous worker queues | Protect shared state with `std::mutex` and `std::lock_guard`; never hold locks across LLM inference passes |
| **Memory Safety** | Bounds checking on untrusted data | Validate all binary buffers, PDF streams, and token inputs before processing |
| **Naming Conventions** | Qt / Modern C++ conventions | Types in `PascalCase`, methods/variables in `camelCase`, constants in `kPascalCase` |

### Storage & Runtime Boundaries
* **User Storage Policy**: All user data (models, SQLite database, and diagnostic logs) must strictly reside in `<Documents>/Carbon ESG/`. Refer to [INSTALLATION.md](INSTALLATION.md) for installation and folder details.
* **Process Boundaries**: The backend server must be executed under tray companion supervision or as a registered system service; direct binary execution is prohibited.

### QML & Client Standards
* **Non-Blocking UI**: Perform all background requests and status updates asynchronously; never block the main GUI thread.
* **Theme Styling**: Use visual iconography/emoji for theme switching without redundant text labels.
* **Responsive Layouts**: Central workspace and sidebar sections must support split-view resizing without child element overflow.

## 3. Reporting Issues & Bugs

| Field | Description | Example |
|---|---|---|
| **Observed Behavior** | Clear description of failure, stack traces, and error outputs | Error dialog: "Model backend initialization failed" |
| **Expected Behavior** | Expected operation per documentation or specification | Engine loads GGUF model and enters ready state |
| **Log Excerpt** | Tail from `<Documents>/Carbon ESG/logs/<Module>_<date>.log` | `[2026-10-31 11:00:00.123] [critical] ...` |
| **System Profile** | OS version, CPU, RAM, GPU model, VRAM, and driver | Windows 11 64-bit, AMD Ryzen 7, 32 GB RAM, RTX 3060 12GB |
| **Toolchain Info** | Compiler, Qt version, CMake version | MSVC 2022 (v143), Qt 6.10.2, CMake 3.28 |
| **Reproduction Steps** | Numbered sequence from a clean state | 1. Launch tray 2. Start engine 3. Drop sample.pdf |

## 4. Pull Request Submissions

* **PR Template**: Pull Requests must follow the repository template in [`.github/pull_request_template.md`](.github/pull_request_template.md).
* **Single Responsibility**: Keep pull requests focused on a single feature, fix, or schema update; do not bundle unrelated changes.
* **Verification Criteria**: Ensure all targets build cleanly, `clang-format` passes, and zero external network calls are introduced.

## 5. Build & Smoke Test Verification

* **Build Commands**: Follow the build and compilation instructions in [README.md#build--installation](README.md#build--installation).
* **Smoke Testing**: Verify changes using the runtime launch sequence documented in [README.md#quick-start](README.md#quick-start).

## 6. License & Code of Conduct

* Contributions are licensed under [GNU General Public License v3.0 (GPLv3)](LICENSE).
* Community interactions are governed by our [Code of Conduct](CODE_OF_CONDUCT.md).
