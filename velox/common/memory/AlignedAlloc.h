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

#include <cstdlib>

#ifdef _WIN32
#include <malloc.h> // _aligned_malloc, _aligned_free
#endif

namespace facebook::velox::memory {

/// Portable aligned allocation. On POSIX uses aligned_alloc, on Windows
/// uses _aligned_malloc. Memory returned by this function MUST be freed
/// with alignedFree(), not plain free().
inline void* alignedAlloc(size_t alignment, size_t size) {
#ifdef _WIN32
  // _aligned_malloc takes (size, alignment) — reversed from POSIX.
  return _aligned_malloc(size, alignment);
#else
  return ::aligned_alloc(alignment, size);
#endif
}

/// Free memory allocated by alignedAlloc.
inline void alignedFree(void* ptr) {
#ifdef _WIN32
  _aligned_free(ptr);
#else
  ::free(ptr);
#endif
}

} // namespace facebook::velox::memory
