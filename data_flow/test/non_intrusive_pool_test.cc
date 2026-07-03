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
#include "gtest/gtest.h"
#include "pw_allocator/layout.h"

namespace android::contexthub::data_flow {
namespace {

TEST(NonIntrusivePoolTest, Construction) {
  std::byte buffer[128];
  pw::ByteSpan memory(buffer);

  // Layout of 16 bytes, aligned to 8
  auto layout = ::pw::allocator::Layout::Of<uint64_t[2]>();
  ASSERT_EQ(layout.size(), 16U);
  ASSERT_EQ(layout.alignment(), 8U);

  std::array<uint64_t, 1> bitmapStorage{};
  NonIntrusivePool pool(memory, layout, bitmapStorage);
  // 128 / 16 = 8 blocks
  // Since buffer is likely aligned to at least 8 (on stack), we should get 8
  // blocks. We can't guarantee stack alignment, but we can check if it is at
  // least 7.
}

TEST(NonIntrusivePoolTest, AllocationAndDeallocation) {
  alignas(16) std::byte buffer[128];
  pw::ByteSpan memory(buffer);

  auto layout = ::pw::allocator::Layout::Of<uint64_t[2]>();
  std::array<uint64_t, 1> bitmapStorage{};
  NonIntrusivePool pool(memory, layout, bitmapStorage);

  // Allocate all blocks
  void *blocks[8];
  for (size_t i = 0; i < 8; ++i) {
    blocks[i] = pool.Allocate();
    ASSERT_NE(blocks[i], nullptr);
    // Check alignment
    EXPECT_EQ(reinterpret_cast<uintptr_t>(blocks[i]) % 8, 0U);
    // Check distinct
    for (size_t j = 0; j < i; ++j) {
      EXPECT_NE(blocks[i], blocks[j]);
    }
  }

  // Pool should be full
  EXPECT_EQ(pool.Allocate(), nullptr);

  // Deallocate one block
  pool.Deallocate(blocks[3]);

  // Should be able to allocate it again
  void *newBlock = pool.Allocate();
  EXPECT_EQ(newBlock, blocks[3]);

  // Pool should be full again
  EXPECT_EQ(pool.Allocate(), nullptr);

  // Deallocate all
  for (size_t i = 0; i < 8; ++i) {
    pool.Deallocate(blocks[i]);
  }
}

TEST(NonIntrusivePoolTest, AlignmentPadding) {
  std::byte buffer[135];  // 128 + 7 bytes padding
  // Force misalignment by starting the span at offset 1 if buffer is aligned
  uintptr_t addr = reinterpret_cast<uintptr_t>(buffer);
  size_t offset = (addr % 8 == 0) ? 1 : 0;

  pw::ByteSpan memory(buffer + offset, 128);

  auto layout = ::pw::allocator::Layout::Of<uint64_t[2]>();
  std::array<uint64_t, 1> bitmapStorage{};
  NonIntrusivePool pool(memory, layout, bitmapStorage);

  // Even with misalignment, we should be able to allocate some blocks.
  // Base will be aligned up, so we lose at most 7 bytes.
  // Available size will be at least 121 bytes.
  // 121 / 16 = 7 blocks.
  void *blocks[8];
  size_t allocated = 0;
  for (size_t i = 0; i < 8; ++i) {
    void *ptr = pool.Allocate();
    if (ptr != nullptr) {
      blocks[i] = ptr;
      allocated++;
      EXPECT_EQ(reinterpret_cast<uintptr_t>(ptr) % 8, 0U);
    }
  }

  EXPECT_GE(allocated, 7U);
  EXPECT_LE(allocated, 8U);

  for (size_t i = 0; i < allocated; ++i) {
    pool.Deallocate(blocks[i]);
  }
}

TEST(NonIntrusivePoolTest, TypedPoolTest) {
  alignas(16) std::byte buffer[128];
  pw::ByteSpan memory(buffer);

  TypedInlineNonIntrusivePool<uint64_t[2], 8> pool(memory);

  void *blocks[8];
  for (size_t i = 0; i < 8; ++i) {
    blocks[i] = pool.Allocate();
    ASSERT_NE(blocks[i], nullptr);
    EXPECT_EQ(reinterpret_cast<uintptr_t>(blocks[i]) % 8, 0U);
  }
  EXPECT_EQ(pool.Allocate(), nullptr);

  for (size_t i = 0; i < 8; ++i) {
    pool.Deallocate(blocks[i]);
  }
}

}  // namespace
}  // namespace android::contexthub::data_flow
