/*
 * Copyright (c) Facebook, Inc. and its affiliates.
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#pragma once

/// Platform compatibility layer for memory-mapped I/O.
///
/// On POSIX: thin wrapper around mmap/munmap/madvise.
/// On Windows: implemented via VirtualAlloc/VirtualFree/VirtualAlloc(MEM_RESET).
///
/// All Velox mmap usage follows one pattern:
///   mmap(nullptr, size, PROT_READ|PROT_WRITE, MAP_PRIVATE|MAP_ANONYMOUS, -1, 0)
/// which maps to:
///   VirtualAlloc(nullptr, size, MEM_COMMIT|MEM_RESERVE, PAGE_READWRITE)

#ifdef _WIN32

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <cerrno>
#include <cstring>

// POSIX compatibility constants
#define PROT_READ 0x1
#define PROT_WRITE 0x2
#define MAP_PRIVATE 0x02
#define MAP_ANONYMOUS 0x20
#define MAP_FAILED ((void*)-1)
#define MADV_DONTNEED 4
#define MADV_HUGEPAGE 14
#define MADV_NOHUGEPAGE 15

inline void* mmap(
    void* /*addr*/,
    size_t length,
    int /*prot*/,
    int /*flags*/,
    int /*fd*/,
    off_t /*offset*/) {
  // All Velox mmap calls use PROT_READ|PROT_WRITE, MAP_PRIVATE|MAP_ANONYMOUS
  void* ptr =
      ::VirtualAlloc(nullptr, length, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
  if (ptr == nullptr) {
    errno = ENOMEM;
    return MAP_FAILED;
  }
  return ptr;
}

inline int munmap(void* addr, size_t /*length*/) {
  // VirtualFree with MEM_RELEASE frees the entire region (length must be 0).
  if (::VirtualFree(addr, 0, MEM_RELEASE) == 0) {
    errno = EINVAL;
    return -1;
  }
  return 0;
}

inline int madvise(void* addr, size_t length, int advice) {
  switch (advice) {
    case MADV_DONTNEED: {
      // Decommit the pages — returns physical memory to OS but keeps the
      // virtual address range reserved. Re-accessing the pages will
      // zero-fill them (same semantics as MADV_DONTNEED on Linux).
      if (::VirtualFree(addr, length, MEM_DECOMMIT) == 0) {
        // Re-commit so the address range stays usable
        errno = EINVAL;
        return -1;
      }
      // Re-commit the decommitted region so it's accessible again
      // (MADV_DONTNEED on Linux doesn't unmap, just zeros on next access)
      if (::VirtualAlloc(addr, length, MEM_COMMIT, PAGE_READWRITE) ==
          nullptr) {
        errno = ENOMEM;
        return -1;
      }
      return 0;
    }
    case MADV_HUGEPAGE:
    case MADV_NOHUGEPAGE:
      // Windows manages large pages differently (requires privilege).
      // Silently ignore huge page hints — this is just a performance hint.
      return 0;
    default:
      errno = EINVAL;
      return -1;
  }
}

#else // POSIX

#include <sys/mman.h>

#endif // _WIN32
