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

#include "chre/platform/shared/nanoapp_loader_manager.h"

#include "chre/platform/log.h"
#include "chre/platform/shared/dram_pw_allocator.h"
#include "chre/util/pigweed/default_pw_allocator.h"
#include "chre/util/singleton_impl.h"

namespace chre {

NanoappLoaderManager &NanoappLoaderManager::get() {
  NanoappLoaderManagerSingleton::init();
  return *NanoappLoaderManagerSingleton::get();
}

void NanoappLoaderManager::initPools(size_t sramCount, size_t dramCount) {
  if (sramCount > 0 && mSramPool == nullptr) {
    mSramPool =
        DefaultPwAllocator::get().MakeUnique<DynamicMemoryPool<NanoappLoader>>(
            sramCount, DefaultPwAllocator::get());
    if (mSramPool == nullptr) {
      LOGE("Failed to allocate SRAM loader pool");
    }
  }

  if (dramCount > 0 && mDramPool == nullptr) {
    mDramPool =
        DramPwAllocator::get().MakeUnique<DynamicMemoryPool<NanoappLoader>>(
            dramCount, DramPwAllocator::get());
    if (mDramPool == nullptr) {
      LOGE("Failed to allocate DRAM loader pool");
    }
  }
}

NanoappLoader *NanoappLoaderManager::create(void *elfInput, size_t elfLen,
                                            bool mapIntoTcm) {
  if (elfInput == nullptr) {
    LOGE("Elf header must not be null");
    return nullptr;
  }

  NanoappLoader *loader = nullptr;

  if (mapIntoTcm && mSramPool != nullptr) {
    loader = mSramPool->allocate(elfInput, elfLen, mapIntoTcm,
                                 DefaultPwAllocator::get());
  } else if (!mapIntoTcm && mDramPool != nullptr) {
    loader = mDramPool->allocate(elfInput, elfLen, mapIntoTcm,
                                 DramPwAllocator::get());
  }

  if (loader == nullptr) {
    LOGW("Loader pool %s for %s, falling back to dynamic allocation",
         ((mapIntoTcm ? mSramPool : mDramPool) == nullptr) ? "uninitialized"
                                                           : "exhausted",
         mapIntoTcm ? "SRAM" : "DRAM");
    pw::Allocator &allocator =
        mapIntoTcm ? static_cast<pw::Allocator &>(DefaultPwAllocator::get())
                   : static_cast<pw::Allocator &>(DramPwAllocator::get());
    loader = NanoappLoader::create(elfInput, elfLen, mapIntoTcm, allocator);
  } else if (!loader->open()) {
    destroy(loader);
    return nullptr;
  }

  return loader;
}

void NanoappLoaderManager::destroy(NanoappLoader *loader) {
  if (loader == nullptr) {
    return;
  }

  if (mSramPool != nullptr && mSramPool->containsAddress(loader)) {
    loader->close();
    mSramPool->deallocate(loader);
  } else if (mDramPool != nullptr && mDramPool->containsAddress(loader)) {
    loader->close();
    mDramPool->deallocate(loader);
  } else {
    NanoappLoader::destroy(loader);
  }
}

template class Singleton<NanoappLoaderManager>;

}  // namespace chre
