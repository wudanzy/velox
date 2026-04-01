# Velox Windows Port — Progress Tracker

> Last Updated: 2026-04-01
> Toolchain: Plain Clang (LLVM) + lld + libc++
> Current Phase: Phase 4 — Build verification
> Branch: `windows-port`

---

## Phase 1: Build System — DONE

### 1.1 CMakeLists.txt — Platform Guards
- **Status**: DONE (commit 8c994ec)
- **File**: `CMakeLists.txt`
- **What**: Added WIN32 block with NOMINMAX/WIN32_LEAN_AND_MEAN, kernel32/advapi32 linking, CMake-native CPU flag detection on Windows, guarded -latomic with NOT WIN32

### 1.2 CMake Dependency Modules
- **Status**: DONE (commit 8c994ec)
- **Files**: `CMake/resolve_dependency_modules/arrow/CMakeLists.txt`, `re2.cmake`, `icu.cmake`, `stemmer.cmake`
- **What**: Platform-portable library names (.lib/.a), Windows BOOST_ROOT fallback, mingw32-make fallback

---

## Phase 2: Platform Abstraction Layer — DONE

### 2.1 Memory (mmap → Folly SysMman.h)
- **Status**: DONE (commits 97893c6, 38767ce)
- **Files**: `MmapCompat.h`, `MmapAllocator.cpp`, `MallocAllocator.cpp`, `MmapArena.cpp`, `MemoryAllocator.cpp`
- **What**: MmapCompat.h delegates to `folly/portability/SysMman.h` on Windows. Eliminated custom VirtualAlloc code.

### 2.2 Dynamic Loading (dlopen → LoadLibrary)
- **Status**: DONE (commit 3cdf997)
- **File**: `DynamicLibraryLoader.cpp`
- **What**: LoadLibrary/GetProcAddress replacing dlopen/dlsym with GetLastError() error reporting

### 2.3 Process/Threading (pthread → Win32)
- **Status**: DONE (commit 3cdf997)
- **Files**: `ProcessBase.h`, `ProcessBase.cpp`
- **What**: pid_t/pthread_t typedefs for Windows. Win32 implementations: GetModuleFileNameA, GetComputerNameA, GetCurrentDirectoryA, _getpid, GetCurrentThreadId, GetThreadTimes→nanoseconds

### 2.4 File I/O (fcntl → Folly portability)
- **Status**: DONE (commits 6774b8d, 38767ce)
- **Files**: `File.h`, `File.cpp`, `SsdFile.cpp`, test utils
- **What**: Uses `folly/portability/Unistd.h`, `Fcntl.h`, `SysUio.h` for pread/pwrite/fsync/ftruncate/open. File.h provides O_* flag mappings. SsdFile.cpp has full Windows I/O path.

### 2.5 Signal Handling
- **Status**: DONE (commits 3cdf997, current)
- **Files**: `MemoryPool.cpp`, `Profiler.cpp`, `SharedArbitrator.cpp`, `ThreadDebugInfo.cpp`
- **What**: SIGBUS→SIGABRT on Windows, Profiler disabled with stubs, pthread.h guard. ThreadDebugInfo.cpp: signal handler and symbolizer guarded with `#ifndef _WIN32`.

### 2.6 Stack Traces
- **Status**: DONE (current)
- **File**: `StackTrace.cpp`
- **What**: Guarded `folly/experimental/symbolizer/StackTrace.h` and `getStackTrace()` call with `#ifndef _WIN32`. Stack traces return empty on Windows (no ELF/DWARF). Temp path uses `%TEMP%` on Windows.

### 2.7 Benchmark/Test Guards
- **Status**: DONE (commits 6774b8d, 3e22954, 38767ce)
- **Files**: `QueryBenchmarkBase.h/.cpp`, `PortUtilTest.cpp`, `UcpTest.cpp`, `SsdFileTest.cpp`
- **What**: Guarded sys/resource.h, sys/time.h, sys/wait.h. Used `folly/portability/Sockets.h`. Guarded getrusage() calls.

---

## Phase 3: Folly Compatibility — DONE

### 3.1 Folly CMake Configuration
- **Status**: DONE (commit 38767ce)
- **File**: `CMake/resolve_dependency_modules/folly/CMakeLists.txt`
- **What**: Added Windows block: link Ws2_32/Iphlpapi, NOMINMAX/WIN32_LEAN_AND_MEAN, disable Linux-only features (PTHREAD, ACCEPT4, GETRANDOM, PIPE2, IFUNC, WEAK_SYMBOLS, LINUX_VDSO), INT128 off.

### 3.2 Folly Portability Integration
- **Status**: DONE (commit 38767ce)
- **What**: Replaced custom pread/pwrite/fsync/open/close implementations with Folly's portability layer. Replaced raw socket headers with `folly/portability/Sockets.h`. MmapCompat.h delegates to Folly's `SysMman.h`.

### 3.3 Assessment
- **95% of Folly usage** (containers, executors, futures, sync, strings) is cross-platform
- EventBase uses libevent backend (Windows-compatible)
- Symbolizer/Fibers properly gated behind `__linux__`
- Remote functions module (Thrift) is optional, can be excluded

---

## Phase 4: Build Verification — IN PROGRESS

### 4.1 CMake Configure
- **Status**: IN PROGRESS
- **What**: Running cmake configure on Windows with Clang to identify remaining issues

### 4.2 Compilation
- **Status**: NOT STARTED

### 4.3 Unit Tests
- **Status**: NOT STARTED

### 4.4 Gluten Integration
- **Status**: NOT STARTED

---

## Commit Log

| Date | Commit | Description |
|------|--------|-------------|
| 2026-04-01 | cb48380 | Add Windows porting plan and progress tracker |
| 2026-04-01 | 8c994ec | Phase 1: CMake build system + dependency module changes |
| 2026-04-01 | 97893c6 | Phase 2.1: MmapCompat.h + memory allocator changes |
| 2026-04-01 | 3cdf997 | Phase 2.2/2.3/2.5: Process, threading, signals, dynamic loading |
| 2026-04-01 | 6774b8d | Phase 2.4: File I/O, test utilities, peripheral POSIX code |
| 2026-04-01 | 3e22954 | Guard SSD corruption test |
| 2026-04-01 | 38767ce | Phase 3: Folly portability integration (-130 lines custom code) |
| 2026-04-01 | (pending) | Phase 4: ThreadDebugInfo, StackTrace, remaining fixes |

---

## Architecture Notes

- **Core engine** (velox/core/, type/, vector/, expression/): Zero POSIX deps
- **All POSIX usage** concentrated in ~20 files under velox/common/
- **Folly portability layer** handles: mmap, pread/pwrite, fsync, sockets, pthreads, unistd
- **Custom compat code** minimized — only File.h O_* flag mappings + MmapCompat.h shim remain
- **Toolchain**: Plain Clang (not Clang-cl) → same `CMAKE_CXX_COMPILER_ID=Clang` as Linux
