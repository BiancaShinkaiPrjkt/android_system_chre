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

#include "data_flow/allocators/bitmap_buddy_allocator.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>

#include "pw_allocator/capability.h"
#include "pw_assert/assert.h"
#include "pw_bytes/span.h"
#include "pw_result/result.h"
#include "pw_status/status.h"

namespace android::contexthub::data_flow {

namespace {

/**
 * Finds the position of the first set bit in the provided integer using bitwise
 * operations.
 */
inline size_t countTrailingZeros64(uint64_t v) {
  if (v == 0) return 64;
  size_t n = 0;
  for (size_t shift = 32; shift > 0; shift /= 2) {
    if ((v & ((1ULL << shift) - 1)) == 0) {
      n += shift;
      v >>= shift;
    }
  }
  return n;
}

/** Returns a bitmask over the range [startBit, endBit]. */
inline uint64_t getBitmask(size_t startBit, size_t endBit) {
  return endBit - startBit + 1 < 64
             ? ((1ULL << (endBit - startBit + 1)) - 1) << startBit
             : ~0ULL;
}

}  // namespace

GenericBitmapBuddyAllocator::GenericBitmapBuddyAllocator(
    pw::ByteSpan region, size_t minBlockSize, size_t numLevels,
    pw::span<uint64_t> mapStorage, pw::span<uint32_t> freeCountsStorage)
    : pw::allocator::AbstractAllocator(kCapabilities),
      mRegion(region),
      kMinBlockSize(minBlockSize),
      kNumLevels(numLevels),
      mMap(mapStorage),
      mFreeCounts(freeCountsStorage) {
  PW_ASSERT(minBlockSize > 0);
  PW_ASSERT((minBlockSize & (minBlockSize - 1)) == 0);
  PW_ASSERT(numLevels > 0);
  PW_ASSERT(mapStorage.size() >= ((1ULL << numLevels) + 63) / 64);
  PW_ASSERT(freeCountsStorage.size() >= numLevels);
  PW_ASSERT((reinterpret_cast<uintptr_t>(region.data()) & (minBlockSize - 1)) ==
            0);

  // All nodes are initialized to 1 (free or descended from a whole free or
  // allocated node).
  std::fill(mMap.begin(), mMap.end(), ~0ULL);
  std::fill(mFreeCounts.begin(), mFreeCounts.end(), 0U);
  // Only the root node starts free.
  mFreeCounts[0] = 1;
}

void *GenericBitmapBuddyAllocator::DoAllocate(Layout layout) {
  const auto kMaxBlockSize = kMinBlockSize << (kNumLevels - 1);
  if (layout.size() == 0 || layout.size() > kMaxBlockSize ||
      layout.alignment() > kMaxBlockSize) {
    return nullptr;
  }

  // Determine the order of block required to satisfy the request. Bump up to a
  // block size that is large enough to guarantee the requested alignment.
  size_t effectiveSize = std::max(layout.size(), layout.alignment());
  size_t blockSize = kMinBlockSize;
  size_t order = 0;
  while (blockSize < effectiveSize) {
    blockSize <<= 1;
    order++;
  }
  PW_ASSERT(order < kNumLevels);

  // Find the smallest level containing a free block to allocate or split.
  size_t baseLevel = (kNumLevels - 1) - order;
  size_t level = baseLevel;
  while (level > 0 && mFreeCounts[level] == 0) {
    level--;
  }
  if (mFreeCounts[level] == 0) {
    return nullptr;
  }

  size_t freeNode = scanLevelForFreeNode(level);
  size_t allocatedNode = splitAndAllocate(freeNode, baseLevel);
  size_t offset = getBlockOffsetAtNode(allocatedNode);
  PW_ASSERT(offset + layout.size() <= mRegion.size());
  return mRegion.data() + offset;
}

void GenericBitmapBuddyAllocator::DoDeallocate(void *ptr) {
  // Calculate and validate the offset of the provided pointer.
  if (ptr == nullptr || mFreeCounts[0] == 1) {
    return;
  }
  const auto *bytePtr = static_cast<const std::byte *>(ptr);
  if (bytePtr < mRegion.data() || bytePtr >= mRegion.data() + mRegion.size()) {
    return;
  }
  auto offset = static_cast<size_t>(bytePtr - mRegion.data());
  if (offset % kMinBlockSize != 0) {
    return;
  }

  // Find the leaf node corresponding to the pointer offset.
  size_t leafIndex = offset / kMinBlockSize;
  size_t leafNode = leafIndex + (1ULL << (kNumLevels - 1));
  // Find the ancestor (possibly the same node) which was allocated.
  size_t node = findAllocatedAncestor(leafNode);
  PW_ASSERT(node);
  // Mark the node free.
  setState(node, NodeState::kFreeOrWholeAncestor);
  mFreeCounts[getLevel(node)]++;
  // Attempt to coalesce free buddies up the tree, starting at this node.
  coalesceBuddies(node);
}

GenericBitmapBuddyAllocator::NodeState GenericBitmapBuddyAllocator::getState(
    size_t node) const {
  size_t wordIdx = node / 64;
  PW_ASSERT(wordIdx < mMap.size());
  size_t bitIdx = node % 64;
  return static_cast<NodeState>((mMap[wordIdx] & (1ULL << bitIdx)) != 0);
}

void GenericBitmapBuddyAllocator::setState(size_t node, NodeState state) {
  size_t wordIdx = node / 64;
  PW_ASSERT(wordIdx < mMap.size());
  size_t bitIdx = node % 64;
  if (state == NodeState::kFreeOrWholeAncestor) {
    mMap[wordIdx] |= (1ULL << bitIdx);
  } else {
    mMap[wordIdx] &= ~(1ULL << bitIdx);
  }
}

size_t GenericBitmapBuddyAllocator::getLevel(size_t node) const {
  size_t level = 0;
  size_t temp = node;
  while (temp > 1) {
    temp /= 2;
    level++;
  }
  return level;
}

size_t GenericBitmapBuddyAllocator::getBlockOffsetAtNode(size_t node) const {
  size_t level = getLevel(node);
  size_t blockSize = kMinBlockSize << (kNumLevels - 1 - level);
  return (node - (1ULL << level)) * blockSize;
}

size_t GenericBitmapBuddyAllocator::scanLevelForFreeNode(size_t level) const {
  size_t node = 1ULL << level;
  size_t endNode = (1ULL << (level + 1)) - 1;
  while (node <= endNode) {
    size_t wordIdx = node / 64;
    size_t bitStart = node % 64;
    size_t lastNodeInWord = wordIdx * 64 + 63;
    size_t endNodeInWord = std::min(lastNodeInWord, endNode);
    size_t bitEnd = endNodeInWord % 64;
    uint64_t mask = getBitmask(bitStart, bitEnd);
    uint64_t word = mMap[wordIdx] & mask;

    // Mask the word for bits in this level and find the first candidate node.
    // Validate the candidate node, skipping the subtree of any allocated
    // anscestor and re-trying.
    do {
      size_t firstSetBit = countTrailingZeros64(word);
      node = wordIdx * 64 + firstSetBit;
      size_t ancestor = findAllocatedAncestor(node);
      if (ancestor == 0) {
        return node;
      }
      // Skip the subtree below the allocated ancestor. Clear any associated
      // bits in the mask.
      node = (ancestor + 1) << (level - getLevel(ancestor));
      size_t unmaskEndBit = std::min(node - 1, endNodeInWord) % 64;
      word &= ~getBitmask(firstSetBit, unmaskEndBit);
    } while (node <= endNodeInWord);
  }
  [[unlikely]];
  PW_ASSERT(node <= endNode);
  return 0;
}

size_t GenericBitmapBuddyAllocator::findAllocatedAncestor(size_t node) const {
  if (getState(node) == NodeState::kSplitOrAllocated) {
    // We will only call this on a potential free node (therefore getState(node)
    // is true) or on a potential allocated node (i.e. not split), therefore the
    // node must be allocated.
    return node;
  } else if (node == 1) {
    return 0;  // The root node is necessarily available as it has no parents.
  }
  do {
    // Move up the tree until we hit the split or allocated ancestor.
    node /= 2;
  } while (getState(node) == NodeState::kFreeOrWholeAncestor && node > 1);
  PW_ASSERT(node >= 1);
  PW_ASSERT(getState(node) != NodeState::kFreeOrWholeAncestor);
  // If both children are not split or allocated, the node was allocated,
  // otherwise it has been split.
  if (getState(node * 2) == NodeState::kFreeOrWholeAncestor &&
      getState(node * 2 + 1) == NodeState::kFreeOrWholeAncestor) {
    return node;
  }
  return 0;
}

size_t GenericBitmapBuddyAllocator::splitAndAllocate(size_t node,
                                                     size_t targetLevel) {
  PW_ASSERT(targetLevel < kNumLevels);
  auto level = getLevel(node);
  do {
    setState(node, NodeState::kSplitOrAllocated);
    mFreeCounts[level]--;
    if (level++ < targetLevel) {
      // If we haven't yet reached the target level, move down the tree and
      // increase the free count at the next level.
      node *= 2;
      mFreeCounts[level] += 2;
    }
  } while (level <= targetLevel);
  return node;
}

void GenericBitmapBuddyAllocator::coalesceBuddies(size_t node) {
  auto level = getLevel(node);
  while (node > 1) {
    size_t buddy = node ^ 1;
    if (getState(buddy) == NodeState::kSplitOrAllocated) {
      return;  // The buddy isn't free, can't coalesce.
    }
    // Remove the buddies from the free count and add the parent.
    mFreeCounts[level] -= 2;
    mFreeCounts[--level]++;
    node /= 2;
    setState(node, NodeState::kFreeOrWholeAncestor);
  }
}

}  // namespace android::contexthub::data_flow
