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

#include "data_flow/allocators/non_intrusive_pool.h"

#include <cstring>
#include "pw_assert/check.h"
#include "pw_bytes/bit.h"
#include "pw_log/log.h"

namespace android::contexthub::data_flow {

namespace {

/**
 * Aligns a value up to the specified alignment.
 *
 * @param val The value to align.
 * @param alignment The alignment boundary. Must be a power of 2.
 * @return The aligned value.
 */
uintptr_t alignUp(uintptr_t val, size_t alignment) {
  PW_DCHECK((alignment & (alignment - 1)) == 0);  // Must be power of 2
  return (val + alignment - 1) & ~(alignment - 1);
}

}  // anonymous namespace

NonIntrusivePool::NonIntrusivePool(pw::ByteSpan sharedMemory,
                                   ::pw::allocator::Layout blockLayout,
                                   pw::span<uint64_t> bitmapStorage)
    : ::pw::allocator::Pool(::pw::allocator::Capabilities{}, blockLayout),
      mSharedMemory(sharedMemory),
      mBitmap(bitmapStorage) {
  uintptr_t start = reinterpret_cast<uintptr_t>(sharedMemory.data());
  mAlignedBase = alignUp(start, blockLayout.alignment());
  uintptr_t end = start + sharedMemory.size();

  if (mAlignedBase < end) {
    size_t availableSize = end - mAlignedBase;
    mNumBlocks = availableSize / blockLayout.size();
  } else {
    mNumBlocks = 0;
  }

  // Limit the number of blocks by the capacity of the provided bitmap.
  size_t maxBlocksFromBitmap = bitmapStorage.size() * 64;
  if (mNumBlocks > maxBlocksFromBitmap) {
    mNumBlocks = maxBlocksFromBitmap;
  }

  // Initialize the bitmap to 0 (all blocks free).
  if (!mBitmap.empty()) {
    std::memset(mBitmap.data(), 0, mBitmap.size() * sizeof(uint64_t));
  }
}

void *NonIntrusivePool::DoAllocate() {
  if (mNumBlocks == 0 || mBitmap.empty()) {
    return nullptr;
  }

  size_t numWords = mBitmap.size();
  for (size_t i = 0; i < numWords; ++i) {
    uint64_t word = mBitmap[i];
    if (word != ~0ULL) {
      uint64_t freeBits = ~word;
      size_t firstFreeBit = cpp20::countr_zero(freeBits);
      size_t globalIndex = i * 64 + firstFreeBit;

      if (globalIndex < mNumBlocks) {
        setAllocated(globalIndex, true);
        return reinterpret_cast<void *>(mAlignedBase +
                                        globalIndex * layout().size());
      }
    }
  }

  return nullptr;
}

void NonIntrusivePool::DoDeallocate(void *ptr) {
  if (ptr == nullptr || mNumBlocks == 0 || mBitmap.empty()) {
    return;
  }

  uintptr_t addr = reinterpret_cast<uintptr_t>(ptr);
  // Sanity check: Ensure the pointer is within the managed range.
  if (addr < mAlignedBase) {
    PW_DCHECK(false);  // Out of range
    return;
  }

  size_t offset = addr - mAlignedBase;
  // Sanity check: Ensure the pointer is aligned to a block boundary.
  if (offset % layout().size() != 0) {
    PW_DCHECK(false);  // Misaligned deallocation
    return;
  }

  size_t index = offset / layout().size();
  // Sanity check: Ensure the calculated index is valid.
  if (index >= mNumBlocks) {
    PW_DCHECK(false);  // Out of range
    return;
  }

  // Sanity check: Ensure we are not freeing an already free block (double
  // free).
  if (!isAllocated(index)) {
    PW_DCHECK(false);  // Double free or freeing unallocated block
    return;
  }

  setAllocated(index, false);
}

bool NonIntrusivePool::isAllocated(size_t index) const {
  size_t wordIndex = index / 64;
  size_t bitIndex = index % 64;
  return (mBitmap[wordIndex] & (1ULL << bitIndex)) != 0;
}

void NonIntrusivePool::setAllocated(size_t index, bool allocated) {
  size_t wordIndex = index / 64;
  size_t bitIndex = index % 64;
  if (allocated) {
    mBitmap[wordIndex] |= (1ULL << bitIndex);
  } else {
    mBitmap[wordIndex] &= ~(1ULL << bitIndex);
  }
}

}  // namespace android::contexthub::data_flow
