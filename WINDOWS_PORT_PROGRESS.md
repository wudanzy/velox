# Velox Windows Port — Progress Tracker

> Last Updated: 2026-04-01
> Toolchain: Plain Clang (LLVM) + lld + libc++
> Current Phase: Phase 2.4 — File I/O
> Current Task: 2.4 — SsdFile.cpp, test utils

---

## Phase 1: Build System

### 1.1 CMakeLists.txt — Platform Guards
- **Status**: DONE (commit 8c994ec)
- **File**: `CMakeLists.txt`
- **What**: Added WIN32 block with NOMINMAX/WIN32_LEAN_AND_MEAN, kernel32/advapi32 linking, CMake-native CPU flag detection on Windows, guarded -latomic with NOT WIN32

### 1.2 CMake Dependency Modules
- **Status**: DONE (commit 8c994ec)
- **Files**: `CMake/resolve_dependency_modules/arrow/CMakeLists.txt`, `re2.cmake`, `icu.cmake`, `stemmer.cmake`
- **What**: Platform-portable library names (.lib/.a), Windows BOOST_ROOT fallback, mingw32-make fallback

### 1.3 Third-Party Deps (build from source with Clang)
- **Status**: NOT STARTED
- **What**: Build folly, arrow, boost, etc. with same plain Clang toolchain

---

## Phase 2: Platform Abstraction Layer

### 2.1 Memory (mmap → VirtualAlloc)
- **Status**: DONE (commit 97893c6)
- **Files**: `MmapCompat.h` (new), `MmapAllocator.cpp`, `MallocAllocator.cpp`, `MmapArena.cpp`, `MemoryAllocator.cpp`
- **What**: Created MmapCompat.h with VirtualAlloc/VirtualFree implementations of mmap/munmap/madvise. Replaced sys/mman.h includes. Guarded sys/resource.h. No-op tracing hooks on Windows.

### 2.2 Dynamic Loading (dlopen → LoadLibrary)
- **Status**: DONE (commit 3cdf997)
- **File**: `DynamicLibraryLoader.cpp`
- **What**: LoadLibrary/GetProcAddress replacing dlopen/dlsym with GetLastError() error reporting

### 2.3 Process/Threading (pthread → Win32)
- **Status**: DONE (commit 3cdf997)
- **Files**: `ProcessBase.h`, `ProcessBase.cpp`
- **What**: pid_t/pthread_t typedefs for Windows. Win32 implementations: GetModuleFileNameA, GetComputerNameA, GetCurrentDirectoryA, _getpid, GetCurrentThreadId, GetThreadTimes→nanoseconds

### 2.4 File I/O (fcntl → Win32)
- **Status**: IN PROGRESS
- **Files**: `File.h`, `File.cpp` (done), `SsdFile.cpp` (in progress), test utils (in progress)
- **What**: Platform-portable file flags (O_RDONLY etc.), pread/pwritev via OVERLAPPED ReadFile/WriteFile, ftruncate→_chsize_s, fsync→_commit, open()→_sopen_s with _O_BINARY

### 2.5 Signal Handling
- **Status**: DONE (commit 3cdf997)
- **Files**: `MemoryPool.cpp`, `Profiler.cpp`, `SharedArbitrator.cpp`
- **What**: SIGBUS→SIGABRT on Windows, Profiler disabled with stubs (Linux perf not available), pthread.h guard

### 2.6 Network/Misc (tests only)
- **Status**: NOT STARTED

---

## Phase 3: Folly Compatibility

### 3.1 Build Folly with Plain Clang
- **Status**: NOT STARTED

### 3.2 Test Velox's Folly Usage
- **Status**: NOT STARTED

---

## Phase 4: Testing

### 4.1 Build Verification
- **Status**: NOT STARTED

### 4.2 Unit Tests
- **Status**: NOT STARTED

### 4.3 Gluten Integration
- **Status**: NOT STARTED

---

## Commit Log

| Date | Commit | Description |
|------|--------|-------------|
| 2026-04-01 | cb48380 | Add Windows porting plan and progress tracker |
| 2026-04-01 | 8c994ec | Phase 1: CMake build system + dependency module changes (5 files) |
| 2026-04-01 | 97893c6 | Phase 2.1: MmapCompat.h + memory allocator changes (5 files) |
| 2026-04-01 | 3cdf997 | Phase 2.2/2.3/2.5: Process, threading, signals, dynamic loading (6 files) |
| 2026-04-01 | (pending) | Phase 2.4: File I/O — File.h, File.cpp, SsdFile.cpp, test utils |

---

## Session Notes

### Session 1 (2026-04-01)
- Completed full codebase analysis with 4 parallel agents
- Key finding: core engine (1,470 files) has ZERO POSIX deps
- All POSIX usage in ~15 files in velox/common/
- Threading is 99% std::thread/mutex (only 8 pthread calls)
- Folly dependency (1,068 includes) is the biggest risk
- Decision: Use **Plain Clang** (not Clang-cl, not MSVC)
  - Reason: Same compiler ID as Linux, minimal CMake changes
  - All deps built from source with same toolchain — no ABI concerns
- Created plan and progress files (cb48380)
- Started Phase 1.1 — CMakeLists.txt platform guards

### Session 2 (2026-04-01)
- Completed Phase 1 (CMake): Root CMakeLists.txt + 4 dependency modules (8c994ec)
- Completed Phase 2.1 (Memory): MmapCompat.h + 4 allocator files (97893c6)
- Completed Phase 2.2 (Dynamic Loading): DynamicLibraryLoader.cpp (3cdf997)
- Completed Phase 2.3 (Process/Threading): ProcessBase.h/.cpp (3cdf997)
- Completed Phase 2.5 (Signals): MemoryPool.cpp, Profiler.cpp, SharedArbitrator.cpp (3cdf997)
- Key API mappings established:
  - mmap→VirtualAlloc, munmap→VirtualFree, madvise→MEM_DECOMMIT+MEM_COMMIT
  - dlopen→LoadLibrary, dlsym→GetProcAddress
  - pthread_self→GetCurrentThreadId, getpid→_getpid
  - clock_gettime(THREAD_CPUTIME)→GetThreadTimes
  - SIGBUS→SIGABRT on Windows

### Session 3 (2026-04-01)
- Committed Phase 2.2/2.3/2.5 as 3cdf997
- Started Phase 2.4 (File I/O) with team of 3 parallel agents
- Completed File.h: Platform-conditional fcntl.h vs io.h with O_* flag definitions
- Completed File.cpp: Full POSIX compat layer with pread/pwritev via OVERLAPPED, ftruncate/_chsize_s, fsync/_commit, open/_sopen_s with _O_BINARY, close/_close, write/_write, folly::preadv compat
- SsdFile.cpp, test utilities: delegated to parallel agents
- Scanning broader velox/ dirs for remaining POSIX deps
