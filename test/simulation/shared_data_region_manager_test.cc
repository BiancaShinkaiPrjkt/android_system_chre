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

#include "chre/core/shared_data_region_manager.h"
#include "chre/core/event_loop_manager.h"
#include "chre/util/unique_ptr.h"
#include "gtest/gtest.h"
#include "pw_allocator/allocator.h"
#include "pw_allocator/pool.h"
#include "test_base.h"

namespace chre {
namespace {

class TrackingAllocator : public pw::Allocator {
 public:
  TrackingAllocator(bool *destroyed) : mDestroyed(destroyed) {}
  ~TrackingAllocator() override {
    if (mDestroyed != nullptr) {
      *mDestroyed = true;
    }
  }

 private:
  void *DoAllocate(pw::allocator::Layout) override {
    return nullptr;
  }
  void DoDeallocate(void *) override {}

  bool DoResize([[maybe_unused]] void* ptr,
                [[maybe_unused]] size_t new_size) override {
    return false;
  }

  bool *mDestroyed;
};

class TrackingPool : public pw::allocator::Pool {
 public:
  TrackingPool(bool *destroyed)
      : pw::allocator::Pool(pw::allocator::Capabilities{},
                            pw::allocator::Layout::Of<int>()),
        mDestroyed(destroyed) {}
  ~TrackingPool() override {
    if (mDestroyed != nullptr) {
      *mDestroyed = true;
    }
  }

 private:
  void *DoAllocate() override {
    return nullptr;
  }
  void DoDeallocate(void *) override {}

  bool *mDestroyed;
};

class SharedDataRegionManagerTest : public SingleThreadTestBase {
 protected:
  void SetUp() override {
    SingleThreadTestBase::SetUp();
    ASSERT_TRUE(EventLoopManagerSingleton::isInitialized());
  }
};

TEST_F(SharedDataRegionManagerTest, SetAndGetAllocator) {
  auto &manager =
      EventLoopManagerSingleton::get()->getSharedDataRegionManager();
  int32_t regionId = 999;

  android::contexthub::data_flow::Region region{};
  manager.handleAllocateDataFlowRegionAsyncResult(0, pw::OkStatus(), regionId,
                                                  region, nullptr);

  bool allocatorDestroyed = false;
  auto allocator = MakeUnique<TrackingAllocator>(&allocatorDestroyed);
  auto *allocatorPtr = allocator.get();

  manager.setAllocator(regionId, std::move(allocator));

  EXPECT_EQ(manager.getAllocator(regionId), allocatorPtr);
  EXPECT_EQ(manager.getPool(regionId), nullptr);

  manager.decrementAllocatedRegionRefCount(regionId);
  EXPECT_TRUE(allocatorDestroyed);
}

TEST_F(SharedDataRegionManagerTest, SetAndGetPool) {
  auto &manager =
      EventLoopManagerSingleton::get()->getSharedDataRegionManager();
  int32_t regionId = 998;

  android::contexthub::data_flow::Region region{};
  manager.handleAllocateDataFlowRegionAsyncResult(0, pw::OkStatus(), regionId,
                                                  region, nullptr);

  bool poolDestroyed = false;
  auto pool = MakeUnique<TrackingPool>(&poolDestroyed);
  auto *poolPtr = pool.get();

  manager.setPool(regionId, std::move(pool));

  EXPECT_EQ(manager.getPool(regionId), poolPtr);
  EXPECT_EQ(manager.getAllocator(regionId), nullptr);

  manager.decrementAllocatedRegionRefCount(regionId);
  EXPECT_TRUE(poolDestroyed);
}

TEST_F(SharedDataRegionManagerTest, AllocatorOverwritesPool) {
  auto &manager =
      EventLoopManagerSingleton::get()->getSharedDataRegionManager();
  int32_t regionId = 997;

  android::contexthub::data_flow::Region region{};
  manager.handleAllocateDataFlowRegionAsyncResult(0, pw::OkStatus(), regionId,
                                                  region, nullptr);

  bool poolDestroyed = false;
  auto pool = MakeUnique<TrackingPool>(&poolDestroyed);
  manager.setPool(regionId, std::move(pool));

  bool allocatorDestroyed = false;
  auto allocator = MakeUnique<TrackingAllocator>(&allocatorDestroyed);
  auto *allocatorPtr = allocator.get();

  manager.setAllocator(regionId, std::move(allocator));

  EXPECT_TRUE(poolDestroyed);
  EXPECT_EQ(manager.getAllocator(regionId), allocatorPtr);
  EXPECT_EQ(manager.getPool(regionId), nullptr);

  manager.decrementAllocatedRegionRefCount(regionId);
  EXPECT_TRUE(allocatorDestroyed);
}

TEST_F(SharedDataRegionManagerTest, PoolOverwritesAllocator) {
  auto &manager =
      EventLoopManagerSingleton::get()->getSharedDataRegionManager();
  int32_t regionId = 996;

  android::contexthub::data_flow::Region region{};
  manager.handleAllocateDataFlowRegionAsyncResult(0, pw::OkStatus(), regionId,
                                                  region, nullptr);

  bool allocatorDestroyed = false;
  auto allocator = MakeUnique<TrackingAllocator>(&allocatorDestroyed);
  manager.setAllocator(regionId, std::move(allocator));

  bool poolDestroyed = false;
  auto pool = MakeUnique<TrackingPool>(&poolDestroyed);
  auto *poolPtr = pool.get();

  manager.setPool(regionId, std::move(pool));

  EXPECT_TRUE(allocatorDestroyed);
  EXPECT_EQ(manager.getPool(regionId), poolPtr);
  EXPECT_EQ(manager.getAllocator(regionId), nullptr);

  manager.decrementAllocatedRegionRefCount(regionId);
  EXPECT_TRUE(poolDestroyed);
}

}  // namespace
}  // namespace chre
