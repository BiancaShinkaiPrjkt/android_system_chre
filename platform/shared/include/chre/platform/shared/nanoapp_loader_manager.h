/*
 * Copyright (C) 2026 The Android Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#ifndef CHRE_PLATFORM_SHARED_NANOAPP_LOADER_MANAGER_H_
#define CHRE_PLATFORM_SHARED_NANOAPP_LOADER_MANAGER_H_

#include <cstddef>

#include "chre/platform/shared/nanoapp_loader.h"
#include "chre/util/dynamic_memory_pool.h"
#include "chre/util/non_copyable.h"
#include "chre/util/singleton.h"
#include "pw_allocator/unique_ptr.h"

namespace chre {

/**
 * Manages the memory allocation and lifecycle of NanoappLoader instances.
 */
class NanoappLoaderManager : public NonCopyable {
 public:
  /**
   * Returns a reference to the NanoappLoaderManager singleton instance,
   * ensuring it is initialized.
   */
  static NanoappLoaderManager &get();

  /**
   * Initializes pre-allocated loader pools for SRAM and DRAM.
   *
   * @param sramCount Number of pre-allocated loaders for SRAM.
   * @param dramCount Number of pre-allocated loaders for DRAM.
   */
  void initPools(size_t sramCount, size_t dramCount);

  /**
   * Creates a NanoappLoader instance using the appropriate memory allocator
   * based on mapIntoTcm and pool availability.
   *
   * @param elfInput Pointer to the raw ELF binary.
   * @param elfLen Length of the ELF binary in bytes.
   * @param mapIntoTcm Whether to map the binary into TCM/SRAM.
   * @return A pointer to the initialized NanoappLoader, or nullptr on failure.
   */
  NanoappLoader *create(void *elfInput, size_t elfLen, bool mapIntoTcm);

  /**
   * Destroys a NanoappLoader instance, closing it and returning its memory
   * to the allocator it was allocated from.
   *
   * @param loader The loader to destroy.
   */
  void destroy(NanoappLoader *loader);

 private:
  pw::UniquePtr<DynamicMemoryPool<NanoappLoader>> mSramPool;
  pw::UniquePtr<DynamicMemoryPool<NanoappLoader>> mDramPool;
};

typedef Singleton<NanoappLoaderManager> NanoappLoaderManagerSingleton;

extern template class Singleton<NanoappLoaderManager>;

}  // namespace chre

#endif  // CHRE_PLATFORM_SHARED_NANOAPP_LOADER_MANAGER_H_
