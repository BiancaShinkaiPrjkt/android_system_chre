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

#include "chre/core/wakeup_stats_manager.h"

#include <cstdint>
#include <cstring>

#include "chre/core/event_loop_manager.h"
#include "chre/platform/assert.h"
#include "chre/platform/log.h"
#include "chre/platform/system_time.h"

namespace chre {

WakeupStatsManager::WakeupStatsManager() {
  initializeBucket(0);
}

void WakeupStatsManager::blameWakeup(Nanoapp *nanoapp, WakeupReason reason) {
  CHRE_ASSERT(nanoapp != nullptr);

  if (!mHostWakeupBlamed.exchange(true)) {
    nanoapp->blameHostWakeup(reason);
  }
}

void WakeupStatsManager::blameWakeup(FrameworkWakeupReason reason) {
  if (!mHostWakeupBlamed.exchange(true)) {
    incrementFrameworkWakeupCount(reason);
  }
}

bool WakeupStatsManager::willWakeupHost() const {
  return !EventLoopManagerSingleton::get()
              ->getPowerControlManager()
              .hostIsAwake() &&
         !mHostWakeupBlamed;
}

void WakeupStatsManager::resetBlameForHostWakeup() {
  mHostWakeupBlamed = false;
}

void WakeupStatsManager::handleCycleWakeupBuckets() {
  mCurrentBucketIndex = (mCurrentBucketIndex + 1) % kNumBuckets;
  initializeBucket(mCurrentBucketIndex);
}

void WakeupStatsManager::initializeBucket(uint8_t index) {
  CHRE_ASSERT(index < kNumBuckets);
  WakeupBucket &bucket = mBuckets[index];
  bucket.creationTimestamp = SystemTime::getMonotonicTime();
  std::memset(bucket.counts, 0, sizeof(bucket.counts));
}

void WakeupStatsManager::incrementFrameworkWakeupCount(
    FrameworkWakeupReason reason) {
  size_t reasonIndex = static_cast<size_t>(reason);
  if (reasonIndex < kNumReasons) {
    uint16_t &count = mBuckets[mCurrentBucketIndex].counts[reasonIndex];
    if (count < UINT16_MAX) {
      count++;
    }

    if (mWakeupCountSinceBoot[reasonIndex] < UINT32_MAX) {
      mWakeupCountSinceBoot[reasonIndex]++;
    }
  }
}

uint32_t WakeupStatsManager::getWakeupCountSinceBoot(
    FrameworkWakeupReason reason) const {
  size_t reasonIndex = static_cast<size_t>(reason);
  return (reasonIndex < kNumReasons) ? mWakeupCountSinceBoot[reasonIndex] : 0;
}

void WakeupStatsManager::logStateToBuffer(DebugDumpWrapper &debugDump) const {
  Nanoseconds now = SystemTime::getMonotonicTime();

  char bucketTags[kNumBuckets][4];
  char bucketLabel = 'A';
  for (size_t i = 0; i < kNumBuckets; ++i) {
    size_t tagIdx = kNumBuckets - 1 - i;
    bucketTags[tagIdx][0] = '[';
    bucketTags[tagIdx][1] = bucketLabel++;
    bucketTags[tagIdx][2] = ']';
    bucketTags[tagIdx][3] = '\0';
  }

  debugDump.print("\n\nFramework Host Wakeup Stats:\n");
  uint64_t nextTimeMins = 0;
  for (size_t i = 0; i < kNumBuckets; ++i) {
    size_t idx = kNumBuckets - 1 - i;
    // Find chronological bucket index: mCurrentBucketIndex is newest
    size_t bucketIdx = (mCurrentBucketIndex + kNumBuckets - idx) % kNumBuckets;
    const WakeupBucket &bucket = mBuckets[bucketIdx];

    if (bucket.creationTimestamp.toRawNanoseconds() == 0) {
      debugDump.print(" Bucket%s: N/A (unused)\n", bucketTags[idx]);
    } else {
      uint64_t currentTimeMins =
          (now - bucket.creationTimestamp).toRawNanoseconds() /
          kOneMinuteInNanoseconds;
      debugDump.print(" Bucket%s: %3" PRIu64 " - %3" PRIu64 " mins ago\n",
                      bucketTags[idx], nextTimeMins, currentTimeMins);
      nextTimeMins = currentTimeMins;
    }
  }

  debugDump.print("\n%32s | %12s | %19s\n", "Framework Wakeup Reason",
                  "Total Wakeup", "Wakeup Histogram");
  debugDump.print("%32s | %12s |", "", "");
  for (size_t i = 0; i < kNumBuckets; ++i) {
    size_t idx = kNumBuckets - 1 - i;
    debugDump.print(" %3s", bucketTags[idx]);
  }
  debugDump.print("\n");

  for (size_t r = 1; r < kNumReasons; ++r) {
    FrameworkWakeupReason reason = static_cast<FrameworkWakeupReason>(r);
    debugDump.print("%32s | %12" PRIu32 " |", getReasonString(reason),
                    mWakeupCountSinceBoot[r]);
    for (size_t i = 0; i < kNumBuckets; ++i) {
      size_t idx = kNumBuckets - 1 - i;
      size_t bucketIdx =
          (mCurrentBucketIndex + kNumBuckets - idx) % kNumBuckets;
      const WakeupBucket &bucket = mBuckets[bucketIdx];
      if (bucket.creationTimestamp.toRawNanoseconds() == 0) {
        debugDump.print(" --");
      } else {
        debugDump.print(" %2" PRIu16, bucket.counts[r]);
      }
      if (i < kNumBuckets - 1) {
        debugDump.print(",");
      }
    }
    debugDump.print("\n");
  }
}

const char *WakeupStatsManager::getReasonString(FrameworkWakeupReason reason) {
  switch (reason) {
    case FrameworkWakeupReason::UNSPECIFIED:
      return "Unspecified";
    case FrameworkWakeupReason::METRIC_LOG:
      return "Metric Log";
    default:
      return "Unknown";
  }
}

}  // namespace chre
