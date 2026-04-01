# Velox Windows Porting Plan

> Status: IN PROGRESS
> Started: 2026-04-01
> Compiler: **Plain Clang (LLVM)** — NOT MSVC, NOT Clang-cl
> Linker: **lld** (LLVM linker)
> C++ stdlib: **libc++** (LLVM's C++ standard library)

## Toolchain Decision

**Plain Clang on Windows** was chosen over Clang-cl and MSVC because:
1. Velox already accepts Clang 15+ — the CMake compiler ID check passes as-is
2. Same flags and behavior as Clang on Linux — minimal CMake changes
3. All dependencies will be built from source with the same Clang — no ABI mismatch concerns
4. No MSVC runtime dependency — cleaner, self-contained build

**NOT using Clang-cl** because:
- Clang-cl emulates MSVC CLI flags, would require more CMake changes
- Clang-cl uses MSVC ABI/STL — potential compatibility issues with folly/other deps
- More flag translation needed (-Wall → /W4, etc.)

**Required installations:**
```
1. LLVM 15+ for Windows (llvm.org or: winget install LLVM.LLVM)
   Includes: clang++, lld, libc++, compiler-rt
2. Windows SDK (for Win32 API headers: windows.h, VirtualAlloc, etc.)
   Install via: Visual Studio Installer → "Windows SDK" component only
3. CMake 3.16+
4. Ninja build system (faster than Make on Windows)
```

**CMake configure command (target):**
```bash
cmake -G Ninja \
  -DCMAKE_C_COMPILER=clang \
  -DCMAKE_CXX_COMPILER=clang++ \
  -DCMAKE_LINKER=lld-link \
  -DCMAKE_CXX_FLAGS="-stdlib=libc++" \
  -DCMAKE_BUILD_TYPE=Release \
  ..
```

## Background

Analysis of the Velox codebase shows that the **core execution engine (1,470+ files)** has
**zero POSIX dependencies**. All platform-specific code is concentrated in ~15 infrastructure
files in `velox/common/`. This makes a Windows port achievable.

## Architecture

```
┌─────────────────────────────────────────────────────┐
│             Core Engine (NO CHANGES NEEDED)          │
│  velox/exec/  velox/expression/  velox/vector/       │
│  velox/type/  velox/functions/   velox/connectors/   │
│  velox/serializers/  velox/core/                     │
│                  1,470+ files, 0 POSIX               │
└────────────────────────┬────────────────────────────┘
                         │ uses
┌────────────────────────▼────────────────────────────┐
│       Platform Abstraction Layer (NEW)               │
│  Approach: #ifdef _WIN32 in existing files           │
│  (inline, no separate OsXxx abstraction files)       │
│                                                      │
│  ~15 files in velox/common/:                         │
│  memory/  → mmap ↔ VirtualAlloc                      │
│  process/ → pthread_self ↔ GetCurrentThreadId        │
│  file/    → fcntl ↔ CreateFile                       │
│  dynamic/ → dlopen ↔ LoadLibrary                     │
└─────────────────────────────────────────────────────┘
```

---

## Phase 1: Build System (Week 1-2)

### 1.1 CMakeLists.txt — Platform Guards
The compiler check already accepts Clang. We need to:
- [ ] Add `if(NOT WIN32)` guards around Unix-only linker flags
- [ ] Replace `bash -c` call (line 393-399) with CMake-native or `if(NOT WIN32)` skip
- [ ] Guard `-pthread` flag (threads are implicit on Windows)
- [ ] Guard `-ldl`, `-lrt`, `-lunwind` (not available on Windows)
- [ ] Add Windows-specific link libraries if needed (kernel32, ws2_32)
- [ ] Add `if(WIN32)` section for Windows SDK include paths

### 1.2 CMake Dependency Modules
- [ ] Check CMake/resolve_dependency_modules/ for Unix assumptions
- [ ] Ensure find_package() calls work on Windows
- [ ] Add Windows library name variants if needed (.lib vs .a)

### 1.3 Third-Party Dependencies — Build ALL from Source with Clang
Since we use plain Clang (not Clang-cl), ALL deps must be built with the same toolchain:
- [ ] folly (critical — 1,068 includes, has partial Windows support)
- [ ] fmt, glog, gflags (should build easily with Clang)
- [ ] Arrow (has Windows support)
- [ ] Boost (header-only parts easy, compiled parts need Clang build)
- [ ] Protobuf, RE2, double-conversion (all have CMake, should work)
- [ ] zlib, zstd, lz4, snappy (all have CMake Windows support)

---

## Phase 2: Platform Abstraction Layer (Week 3-6)

Strategy: Use `#ifdef _WIN32` directly in existing files. No separate abstraction
layer files — keep changes minimal and localized.

### 2.1 Memory Allocator (HARDEST — P0)
- [ ] MmapAllocator.cpp: `#ifdef _WIN32` with VirtualAlloc/VirtualFree
- [ ] MallocAllocator.cpp: same treatment
- [ ] MemoryAllocator.cpp: same treatment
- [ ] SizeClass.cpp: check if mmap used directly
- [ ] Key mapping:
  - `mmap(PROT_READ|PROT_WRITE, MAP_PRIVATE|MAP_ANONYMOUS)` → `VirtualAlloc(MEM_COMMIT|MEM_RESERVE, PAGE_READWRITE)`
  - `munmap()` → `VirtualFree(MEM_RELEASE)`
  - `madvise(MADV_DONTNEED)` → `VirtualAlloc(MEM_RESET)` or `DiscardVirtualMemory()`
  - `madvise(MADV_WILLNEED)` → `PrefetchVirtualMemory()`

### 2.2 Dynamic Library Loading (P2)
- [ ] DynamicLibraryLoader.cpp:
  - `dlopen()` → `LoadLibraryA()`
  - `dlsym()` → `GetProcAddress()`
  - `dlclose()` → `FreeLibrary()`
  - `dlerror()` → `GetLastError()` + `FormatMessage()`

### 2.3 Process & Threading (P1)
- [ ] ProcessBase.cpp: `pthread_self()` → `GetCurrentThreadId()`
- [ ] Profiler.cpp: `#ifdef _WIN32` to disable (Linux perf-specific, no Windows equivalent)
- [ ] StackTrace.cpp: check if needs porting (may use libunwind)

### 2.4 File I/O (P1)
- [ ] File.cpp: abstract fcntl operations
- [ ] SsdFile.cpp: file locking and direct I/O
- [ ] FileSink.cpp: mmap for file writing → `CreateFileMapping` + `MapViewOfFile`
- [ ] Path separators: Velox likely uses `/` everywhere — works on Windows with most APIs

### 2.5 Signal Handling (P1)
- [ ] `#ifdef _WIN32` to use `SetUnhandledExceptionFilter()` for crash handling
- [ ] Or: disable signal-based profiling on Windows
- [ ] ~4 files affected

### 2.6 Misc POSIX (P2 — mostly tests)
- [ ] sys/socket.h → `winsock2.h` + `ws2tcpip.h` (3 test files)
- [ ] netinet/in.h → `winsock2.h` (5 test files)
- [ ] pwd.h → skip or stub (2 files, likely tests)
- [ ] sys/resource.h → `GetProcessMemoryInfo()` (4 files)

---

## Phase 3: Folly Compatibility (Week 3-5, parallel with Phase 2)

### 3.1 Build Folly with Plain Clang on Windows
- [ ] Clone folly, build with same Clang/libc++ toolchain
- [ ] folly's own CMake should detect Clang — verify it works
- [ ] Build folly's dependencies: glog, gflags, double-conversion, libevent, openssl

### 3.2 Test Velox's Folly Usage
Velox uses these folly components (must verify each works on Windows):
- [ ] `folly::Synchronized` (thread synchronization)
- [ ] `folly::ThreadLocal` (thread-local storage)
- [ ] `folly::Future` / `folly::Promise` (async)
- [ ] `folly::IOBuf` (zero-copy buffers)
- [ ] `folly::F14Map` / `folly::F14Set` (fast hash containers)
- [ ] `folly::Range` / `folly::StringPiece` (string views)
- [ ] `folly::Format` (string formatting)
- [ ] `folly::ThreadCachedInt` (atomic counters)
- [ ] `folly::CPortability` (compiler detection macros)

### 3.3 Handle Folly Gaps
- [ ] If any folly feature fails on Windows, create a thin shim
- [ ] Or: patch folly for Windows (contributes back upstream)

---

## Phase 4: Testing & Stabilization (Week 6-8)

### 4.1 Build Verification
- [ ] CMake configure succeeds on Windows with Clang
- [ ] Core libraries compile: velox/vector, velox/type, velox/expression
- [ ] Full libvelox.dll (or velox.lib) builds
- [ ] All dependencies link correctly

### 4.2 Unit Tests
- [ ] velox/vector tests pass
- [ ] velox/expression tests pass
- [ ] velox/exec tests pass
- [ ] velox/functions tests pass
- [ ] velox/connectors tests pass (may skip HDFS)

### 4.3 Integration with Gluten
- [ ] Build Gluten's C++ JNI bridge on Windows
- [ ] Load libvelox from Java via JNI
- [ ] Run a simple Spark query through Gluten → Velox on Windows

---

## Key Files to Modify

| File | Change | Priority |
|------|--------|----------|
| `CMakeLists.txt` | WIN32 guards for flags, bash skip | P0 |
| `velox/common/memory/MmapAllocator.cpp` | mmap → VirtualAlloc | P0 |
| `velox/common/memory/MallocAllocator.cpp` | mmap → VirtualAlloc | P0 |
| `velox/common/memory/MemoryAllocator.cpp` | mmap → VirtualAlloc | P0 |
| `velox/common/process/ProcessBase.cpp` | pthread → GetCurrentThreadId | P1 |
| `velox/common/process/Profiler.cpp` | Disable on Windows | P1 |
| `velox/common/file/File.cpp` | fcntl → Win32 File API | P1 |
| `velox/common/caching/SsdFile.cpp` | fcntl → Win32 File API | P1 |
| `velox/dwio/common/FileSink.cpp` | mmap → MapViewOfFile | P1 |
| `velox/common/dynamic/DynamicLibraryLoader.cpp` | dlopen → LoadLibrary | P2 |

---

## Risk Register

| Risk | Impact | Mitigation |
|------|--------|-----------|
| Folly doesn't build with plain Clang on Windows | HIGH | Folly CI tests MSVC; may need patches for Clang path |
| libc++ missing Windows features | MEDIUM | Fall back to libstdc++ from MSYS2 if needed |
| VirtualAlloc semantics differ from mmap | MEDIUM | Well-documented; similar enough for allocator use |
| Hidden POSIX in templates/macros | LOW | Caught during compilation |
| lld linker issues on Windows | LOW | lld is battle-tested on Windows via Chrome/Firefox builds |
