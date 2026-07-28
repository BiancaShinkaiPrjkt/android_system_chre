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

#ifndef CHRE_UTIL_DYNAMIC_MEMORY_POOL_IMPL_H_
#define CHRE_UTIL_DYNAMIC_MEMORY_POOL_IMPL_H_

#include "chre/util/dynamic_memory_pool.h"

#include <cstddef>
#include <type_traits>
#include <utility>

#include "chre/platform/assert.h"
#include "chre/platform/log.h"
#include "chre/platform/memory.h"
#include "chre/platform/shared/memory.h"

namespace chre {

template <typename ElementType>
DynamicMemoryPool<ElementType>::DynamicMemoryPool(size_t size, bool useDram)
    : mSize(size), mUseDram(useDram) {
  if (mSize == 0) {
    return;
  }

  mNumActiveTrackerBlocks =
      mSize / kBitSizeOfUInt32 + (mSize % kBitSizeOfUInt32 == 0 ? 0 : 1);

  size_t blocksSize = sizeof(MemoryPoolBlock) * mSize;
  if (mUseDram) {
    mBlocks = static_cast<MemoryPoolBlock *>(chre::memoryAllocDram(blocksSize));
  } else {
    mBlocks = static_cast<MemoryPoolBlock *>(chre::memoryAlloc(blocksSize));
  }

  if (mBlocks == nullptr) {
    LOG_OOM();
    return;
  }

  size_t trackerSize = sizeof(uint32_t) * mNumActiveTrackerBlocks;
  if (mUseDram) {
    mActiveTrackerBlocks =
        static_cast<uint32_t *>(chre::memoryAllocDram(trackerSize));
  } else {
    mActiveTrackerBlocks =
        static_cast<uint32_t *>(chre::memoryAlloc(trackerSize));
  }

  if (mActiveTrackerBlocks == nullptr) {
    LOG_OOM();
    if (mUseDram) {
      chre::memoryFreeDram(mBlocks);
    } else {
      chre::memoryFree(mBlocks);
    }
    mBlocks = nullptr;
    return;
  }

  for (size_t i = 0; i < mSize; ++i) {
    mBlocks[i].mNextFreeBlockIndex = i + 1;
  }
  for (size_t i = 0; i < mNumActiveTrackerBlocks; ++i) {
    mActiveTrackerBlocks[i] = 0;
  }
  mFreeBlockCount = mSize;
}

template <typename ElementType>
DynamicMemoryPool<ElementType>::~DynamicMemoryPool() {
  if (mBlocks == nullptr) {
    return;
  }

  if constexpr (!std::is_trivially_destructible<ElementType>::value) {
    for (size_t i = 0; i < mNumActiveTrackerBlocks; ++i) {
      for (size_t j = 0; j < kBitSizeOfUInt32; ++j) {
        size_t blockIndex = (i * kBitSizeOfUInt32) + j;
        if (blockIndex >= mSize) {
          break;
        }
        if (mActiveTrackerBlocks != nullptr) {
          bool isElementActive = ((mActiveTrackerBlocks[i] >> j) % 2) > 0;
          if (isElementActive) {
            mBlocks[blockIndex].mElement.~ElementType();
          }
        }
      }
    }
  }

  if (mUseDram) {
    chre::memoryFreeDram(mBlocks);
    chre::memoryFreeDram(mActiveTrackerBlocks);
  } else {
    chre::memoryFree(mBlocks);
    chre::memoryFree(mActiveTrackerBlocks);
  }
}

template <typename ElementType>
template <typename... Args>
ElementType *DynamicMemoryPool<ElementType>::allocate(Args &&...args) {
  if (mFreeBlockCount == 0 || mBlocks == nullptr) {
    return nullptr;
  }

  size_t blockIndex = mNextFreeBlockIndex;
  mNextFreeBlockIndex = mBlocks[blockIndex].mNextFreeBlockIndex;
  mFreeBlockCount--;
  setBlockActiveStatus(blockIndex, /* isActive= */ true);

  ElementType *element = &mBlocks[blockIndex].mElement;
  new (element) ElementType(std::forward<Args>(args)...);
  return element;
}

template <typename ElementType>
void DynamicMemoryPool<ElementType>::deallocate(ElementType *element) {
  if (element == nullptr) {
    return;
  }

  size_t blockIndex;
  bool success = getBlockIndex(element, &blockIndex);
  CHRE_ASSERT(success);
  if (success) {
    element->~ElementType();
    mBlocks[blockIndex].mNextFreeBlockIndex = mNextFreeBlockIndex;
    mNextFreeBlockIndex = blockIndex;
    mFreeBlockCount++;
    setBlockActiveStatus(blockIndex, /* isActive= */ false);
  }
}

template <typename ElementType>
bool DynamicMemoryPool<ElementType>::containsAddress(ElementType *element) {
  size_t temp;
  return getBlockIndex(element, &temp);
}

template <typename ElementType>
ElementType *DynamicMemoryPool<ElementType>::allocateMemory() {
  if (mFreeBlockCount == 0 || mBlocks == nullptr) {
    return nullptr;
  }

  size_t blockIndex = mNextFreeBlockIndex;
  mNextFreeBlockIndex = mBlocks[blockIndex].mNextFreeBlockIndex;
  mFreeBlockCount--;
  setBlockActiveStatus(blockIndex, /* isActive= */ true);

  return &mBlocks[blockIndex].mElement;
}

template <typename ElementType>
void DynamicMemoryPool<ElementType>::deallocateMemory(ElementType *element) {
  if (element == nullptr) {
    return;
  }

  size_t blockIndex;
  bool success = getBlockIndex(element, &blockIndex);
  CHRE_ASSERT(success);
  if (success) {
    mBlocks[blockIndex].mNextFreeBlockIndex = mNextFreeBlockIndex;
    mNextFreeBlockIndex = blockIndex;
    mFreeBlockCount++;
    setBlockActiveStatus(blockIndex, /* isActive= */ false);
  }
}

template <typename ElementType>
bool DynamicMemoryPool<ElementType>::getBlockIndex(ElementType *element,
                                                   size_t *indexOutput) {
  if (element == nullptr || mBlocks == nullptr) {
    return false;
  }

  uintptr_t elementAddr = reinterpret_cast<uintptr_t>(element);
  uintptr_t blocksAddr = reinterpret_cast<uintptr_t>(mBlocks);
  uintptr_t blockEndAddr = blocksAddr + sizeof(MemoryPoolBlock) * mSize;

  if (elementAddr >= blocksAddr && elementAddr < blockEndAddr &&
      (elementAddr - blocksAddr) % sizeof(MemoryPoolBlock) == 0) {
    *indexOutput = (elementAddr - blocksAddr) / sizeof(MemoryPoolBlock);
    return true;
  }
  return false;
}

template <typename ElementType>
void DynamicMemoryPool<ElementType>::setBlockActiveStatus(size_t blockIndex,
                                                          bool isActive) {
  if (mActiveTrackerBlocks != nullptr) {
    size_t block = blockIndex / kBitSizeOfUInt32;
    size_t bit = blockIndex % kBitSizeOfUInt32;
    if (isActive) {
      mActiveTrackerBlocks[block] |= (1u << bit);
    } else {
      mActiveTrackerBlocks[block] &= ~(1u << bit);
    }
  }
}

}  // namespace chre

#endif  // CHRE_UTIL_DYNAMIC_MEMORY_POOL_IMPL_H_
