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
/// On POSIX: includes <sys/mman.h> directly (plus MADV_* constants that may
///   be missing on older kernels).
/// On Windows: delegates to Folly's <folly/portability/SysMman.h> which
///   provides mmap/munmap/madvise via VirtualAlloc/VirtualFree. We only add
///   MADV_HUGEPAGE and MADV_NOHUGEPAGE which Folly does not define.

#ifdef _WIN32

#include <folly/portability/SysMman.h>

// Folly's SysMman.h provides mmap, munmap, madvise, mlock, munlock, mprotect,
// and constants: PROT_*, MAP_*, MAP_FAILED, MADV_NORMAL, MADV_DONTNEED,
// MADV_SEQUENTIAL, MADV_POPULATE_READ, MADV_COLLAPSE.
//
// Add Linux-style huge page hints that Velox uses. Folly's madvise on Windows
// is a no-op, so these will be silently ignored (which is the correct behavior
// — they are performance hints only).
#ifndef MADV_HUGEPAGE
#define MADV_HUGEPAGE 14
#endif
#ifndef MADV_NOHUGEPAGE
#define MADV_NOHUGEPAGE 15
#endif

#else // POSIX

#include <sys/mman.h>

// Ensure MADV_HUGEPAGE / MADV_NOHUGEPAGE are available even on older kernels.
#ifndef MADV_HUGEPAGE
#define MADV_HUGEPAGE 14
#endif
#ifndef MADV_NOHUGEPAGE
#define MADV_NOHUGEPAGE 15
#endif

#endif // _WIN32
