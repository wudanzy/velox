# Velox Windows Port — Progress Tracker

> Last Updated: 2026-04-01
> Toolchain: Plain Clang (LLVM) + lld + libc++
> Current Phase: Phase 1 — Build System
> Current Task: 1.1 — CMakeLists.txt Platform Guards

---

## Phase 1: Build System

### 1.1 CMakeLists.txt — Platform Guards
- **Status**: NOT STARTED
- **File**: `CMakeLists.txt`
- **What**: Add `if(NOT WIN32)` guards around Unix-only linker flags, skip bash call
- **Notes**: Compiler check already accepts Clang — no change needed there

### 1.2 CMake Dependency Modules
- **Status**: NOT STARTED
- **What**: Check CMake/resolve_dependency_modules/ for Unix assumptions

### 1.3 Third-Party Deps (build from source with Clang)
- **Status**: NOT STARTED
- **What**: Build folly, arrow, boost, etc. with same plain Clang toolchain

---

## Phase 2: Platform Abstraction Layer

### 2.1 Memory (mmap → VirtualAlloc)
- **Status**: NOT STARTED
- **Files**: MmapAllocator.cpp, MallocAllocator.cpp, MemoryAllocator.cpp

### 2.2 Dynamic Loading (dlopen → LoadLibrary)
- **Status**: NOT STARTED
- **Files**: DynamicLibraryLoader.cpp

### 2.3 Process/Threading (pthread → Win32)
- **Status**: NOT STARTED
- **Files**: ProcessBase.cpp, Profiler.cpp

### 2.4 File I/O (fcntl → Win32)
- **Status**: NOT STARTED
- **Files**: File.cpp, SsdFile.cpp, FileSink.cpp

### 2.5 Signal Handling
- **Status**: NOT STARTED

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
| | | |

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
- Created plan and progress files
- Next: Start Phase 1.1 — CMakeLists.txt platform guards
