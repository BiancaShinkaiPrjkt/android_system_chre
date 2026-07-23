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

#define PW_LOG_MODULE_NAME "DATA_FLOW.Allocator"

#include "data_flow/data_flow_allocator.h"

#include <algorithm>
#include <cstddef>

#include "pw_assert/assert.h"
#include "pw_log/log.h"

namespace android::contexthub::data_flow {
namespace {

constexpr uint32_t nextPowerOf2(uint32_t v) {
  if (v == 0) {
    return 1;
  }
  v--;
  v |= v >> 1;
  v |= v >> 2;
  v |= v >> 4;
  v |= v >> 8;
  v |= v >> 16;
  v++;
  return v;
}

constexpr size_t alignUp(size_t val, size_t alignment) {
  return (val + alignment - 1) & ~(alignment - 1);
}

}  // namespace

DataFlowAllocator::MetadataBlockHeader::MetadataBlockHeader()
    : allocatedCount(0), totalCount(kSlotsPerBlock) {}

DataFlowAllocator::DataFlowAllocator(pw::ByteSpan region)
    : pw::allocator::AbstractAllocator(pw::allocator::Capabilities()),
      mBuddyAllocator(region, kMinBlockSize) {
  PW_ASSERT(region.size() >= kMinBlockSize);
  PW_LOG_INFO("Initialized DataFlowAllocator managing %zu bytes",
              region.size());
}

pw::Result<void *> DataFlowAllocator::allocateMetadata() {
  // TODO(b/511307981): Add an optional local allocator parameter to the
  // constructor. In host-to-offload scenarios, the backing memory region
  // (mBuddyAllocator) is shared with the consumer, making it vulnerable to
  // memory corruption if a malicious or buggy consumer overwrites shared memory
  // that the producer relies on (e.g., free list pointers or block metadata).
  // To prevent this, if a local allocator is provided, we should allocate
  // MetadataBlockHeader and FreeSlot nodes from the producer-local memory
  // instead of embedding them within the shared blocks/slots. This ensures the
  // producer's internal tracking state remains protected from consumer-side
  // overwrites.

  // 1. Find a block with free slots
  MetadataBlockHeader *targetBlock = nullptr;
  for (MetadataBlockHeader &block : mMetadataBlocks) {
    if (!block.freeSlots.empty()) {
      targetBlock = &block;
      break;
    }
  }

  // 2. If no block has free slots, allocate a new block
  if (targetBlock == nullptr) {
    MetadataBlock *block = mBuddyAllocator.New<MetadataBlock>();
    if (block == nullptr) {
      PW_LOG_ERROR(
          "Failed to allocate a new metadata block (1KB) from buddy allocator: "
          "out of memory");
      return pw::Status::ResourceExhausted();
    }
    targetBlock = &block->header;
    PW_LOG_INFO("Allocated a new metadata block (1KB) from buddy allocator");

    mMetadataBlocks.push_front(*targetBlock);

    for (size_t i = 0; i < kSlotsPerBlock; ++i) {
      targetBlock->freeSlots.push_front(block->slots[i].freeListNode);
    }
  }

  // 3. Allocate a slot from the target block
  PW_ASSERT(!targetBlock->freeSlots.empty());
  FreeSlot &slot = targetBlock->freeSlots.front();
  targetBlock->freeSlots.pop_front();
  targetBlock->allocatedCount++;

  return static_cast<void *>(&slot);
}

void DataFlowAllocator::deallocateMetadata(void *ptr) {
  if (ptr == nullptr) {
    return;
  }

  MetadataBlockHeader *block = getMetadataBlock(ptr);
  PW_ASSERT(block != nullptr);

  // Re-construct FreeSlot at ptr because the user might have overwritten it
  // with their allocated object, corrupting the intrusive list link pointers.
  FreeSlot *slot = new (ptr) FreeSlot();
  block->freeSlots.push_front(*slot);
  block->allocatedCount--;
  PW_LOG_DEBUG("Deallocated metadata slot: ptr=%p", ptr);

  if (block->allocatedCount == 0) {
    mMetadataBlocks.remove(*block);
    // Clear the slots list to satisfy intrusive list assertions
    block->freeSlots.clear();

    MetadataBlock *metadataBlock = reinterpret_cast<MetadataBlock *>(block);
    mBuddyAllocator.Delete(metadataBlock);
    PW_LOG_INFO(
        "Destroyed an empty metadata block (1KB) and returned memory to buddy "
        "allocator");
  }
}

pw::Result<DataFlowAllocator::AllocConfig> DataFlowAllocator::calculateConfig(
    size_t elementSize, size_t elementAlign, size_t minElements,
    size_t maxElements, ::pw::allocator::Layout blockHeaderLayout) {
  if (elementSize == 0 || maxElements == 0 || minElements > maxElements) {
    PW_LOG_ERROR(
        "Invalid arguments to calculateConfig: elementSize=%zu, "
        "minElements=%zu, maxElements=%zu",
        elementSize, minElements, maxElements);
    return pw::Status::InvalidArgument();
  }

  size_t selectedBlockSize = 0;
  size_t selectedMinBlockCount = 0;
  size_t selectedMaxBlockCount = 0;
  size_t selectedBlockCapacity = 0;
  float minCost = -1.0f;

  // Determine the maximum number of blocks (k) to split maxElements into.
  // We cap this at kMaxBlocksPerDataFlow to prevent excessive traversal
  // overhead.
  size_t maxK = std::min(maxElements, kMaxBlocksPerDataFlow);
  if (maxK == 0) {
    maxK = 1;
  }

  // Iterate through all possible block counts (k) to evaluate their memory
  // costs.
  for (size_t k = 1; k <= maxK; ++k) {
    // 1. Calculate the target elements per block and minimum block size
    // requirement.
    size_t cTarget = (maxElements + k - 1) / k;  // ceil(maxElements / k)

    // Account for padding between header and first element due to element
    // alignment.
    size_t effectiveHeaderSize =
        alignUp(blockHeaderLayout.size(), elementAlign);
    size_t minBlockSizeReq = effectiveHeaderSize + cTarget * elementSize;
    if (minBlockSizeReq < kMetadataSlotSize) {
      minBlockSizeReq = kMetadataSlotSize;
    }

    // 2. Align the block size to the nearest power of 2 (Physical block size).
    // We add kBuddyHeaderSize to account for the buddy allocator's own header
    // overhead.
    size_t blockSize = std::max<size_t>(
        nextPowerOf2(minBlockSizeReq + kBuddyHeaderSize), kMinBlockSize);

    // 3. Calculate the actual maximized capacity of the block.
    // The usable size of the block is blockSize - kBuddyHeaderSize.
    // Note: Mathematically guaranteed that usableBlockSize >=
    // effectiveHeaderSize and cFinal >= 1.
    size_t usableBlockSize = blockSize - kBuddyHeaderSize;
    size_t cFinal = (usableBlockSize - effectiveHeaderSize) / elementSize;

    // 4. Calculate memory waste at minimum load.
    size_t blocksNeededAtMin = (minElements + cFinal - 1) / cFinal;
    float wMin = static_cast<float>(blocksNeededAtMin * blockSize) -
                 static_cast<float>(minElements * elementSize);

    // 5. Calculate memory waste at maximum load.
    float wMax = static_cast<float>(k * blockSize) -
                 static_cast<float>(maxElements * elementSize);

    // 6. Compute total cost as a weighted sum of waste at minimum and maximum
    // loads. We assume the queue operates at or near its minimum capacity
    // (minElements) for the vast majority of its lifetime (e.g., 80% of the
    // time), only expanding to maxElements during transient traffic spikes (20%
    // of the time). Thus, we heavily penalize waste at minimum load to optimize
    // for the common case.
    // TODO(b/500044217): Consider making these weights configurable parameters
    // with these defaults.
    float cost = 0.8f * wMin + 0.2f * wMax;

    // 7. Track the configuration with the minimum cost.
    if (minCost < 0.0f || cost < minCost) {
      minCost = cost;
      selectedBlockSize = blockSize;
      selectedMinBlockCount = blocksNeededAtMin;
      selectedMaxBlockCount = k;
      selectedBlockCapacity = cFinal;
    }
  }

  if (selectedBlockSize == 0) {
    PW_LOG_ERROR(
        "Failed to find a valid block configuration for elementSize=%zu, "
        "minElements=%zu, maxElements=%zu",
        elementSize, minElements, maxElements);
    return pw::Status::Internal();
  }

  // The blockLayout returned represents the USABLE layout of the block,
  // which is (physical block size - buddy overhead). This can be passed
  // directly to Allocate().
  size_t minRequiredBytes =
      selectedMaxBlockCount * selectedBlockSize + kMetadataBlockSize;
  return AllocConfig{
      .blockLayout = ::pw::allocator::Layout(
          selectedBlockSize - kBuddyHeaderSize,
          std::max(elementAlign, blockHeaderLayout.alignment())),
      .blockCapacity = selectedBlockCapacity,
      .minBlockCount = selectedMinBlockCount,
      .maxBlockCount = selectedMaxBlockCount,
      .minRequiredBytes = minRequiredBytes,
  };
}

void *DataFlowAllocator::DoAllocate(::pw::allocator::Layout layout) {
  if (layout.size() < kMetadataSlotSize) {
    auto result = allocateMetadata();
    if (result.ok()) {
      PW_LOG_DEBUG("Allocated metadata slot: ptr=%p, size=%zu", *result,
                   layout.size());
      return *result;
    }
    PW_LOG_ERROR("Metadata slot allocation failed for size=%zu: status=%d",
                 layout.size(), static_cast<int>(result.status().code()));
    return nullptr;
  } else {
    void *allocated = mBuddyAllocator.Allocate(layout);
    if (allocated != nullptr) {
      PW_LOG_INFO("Allocated data block: ptr=%p, size=%zu, alignment=%zu",
                  allocated, layout.size(), layout.alignment());
    } else {
      PW_LOG_ERROR(
          "Data block allocation failed from buddy allocator: size=%zu, "
          "alignment=%zu",
          layout.size(), layout.alignment());
    }
    return allocated;
  }
}

void DataFlowAllocator::DoDeallocate(void *ptr) {
  if (ptr == nullptr) {
    return;
  }
  if (getMetadataBlock(ptr) != nullptr) {
    deallocateMetadata(ptr);
  } else {
    PW_LOG_INFO("Deallocating data block: ptr=%p", ptr);
    mBuddyAllocator.Deallocate(ptr);
  }
}

DataFlowAllocator::MetadataBlockHeader *DataFlowAllocator::getMetadataBlock(
    void *ptr) {
  uintptr_t addr = reinterpret_cast<uintptr_t>(ptr);
  for (MetadataBlockHeader &block : mMetadataBlocks) {
    uintptr_t blockStart = reinterpret_cast<uintptr_t>(&block);
    uintptr_t blockEnd = blockStart + sizeof(MetadataBlock);
    if (addr >= blockStart && addr < blockEnd) {
      return &block;
    }
  }
  return nullptr;
}

}  // namespace android::contexthub::data_flow
