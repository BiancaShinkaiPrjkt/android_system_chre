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

#ifndef LOCATION_LBS_CONTEXTHUB_TEST_SUITE_CHRE_FAKE_API_CHRE_API_DATA_FLOW_FAKE_H_
#define LOCATION_LBS_CONTEXTHUB_TEST_SUITE_CHRE_FAKE_API_CHRE_API_DATA_FLOW_FAKE_H_

#include <cstddef>
#include <cstdint>
#include <functional>

#include "chre_api/chre/data_flow.h"

namespace lbs::contexthub {

// This class can be used in conjunction with
// FakeChreApiProvider::SetChreApiFunctions to overwrite what the CHRE data flow
// API functions return in unit tests and when run on the CHRE simulator.
class ChreApiDataFlowFunctions {
 public:
  ChreApiDataFlowFunctions();
  virtual ~ChreApiDataFlowFunctions() = default;

  // These APIs are defined at
  // chre_api/include/chre_api/chre/data_flow.h
  std::function<uint32_t(uint32_t, uint64_t, uint32_t, uint32_t, uint32_t,
                         uint32_t, uint32_t, uint32_t, const char *,
                         uint32_t *)>
      CreateAsync;
  std::function<uint32_t(uint32_t)> Destroy;
  std::function<uint32_t(uint64_t, uint64_t, uint32_t,
                         const struct chreDataFlowSinkPolicy *)>
      SourceAddSinkAsync;
  std::function<uint32_t(
      uint64_t, uint64_t, uint32_t, const struct chreDataFlowSinkPolicy *,
      void *, size_t, uint32_t, uint16_t, uint32_t, chreMessageFreeFunction *)>
      SourceAddSinkOverSessionAsync;
  std::function<uint32_t(uint64_t, uint64_t, uint32_t,
                         const struct chreDataFlowSinkPolicy *)>
      SourceConfigureSink;
  std::function<uint32_t(uint32_t, uint32_t, void **, uint32_t *)>
      SourceReserve;
  std::function<uint32_t(uint32_t, uint32_t)> SourceCommit;
  std::function<uint32_t(uint32_t, const void *, uint32_t, bool, uint32_t *)>
      SourcePush;
  std::function<uint32_t(uint32_t, uint32_t)> SourceTruncateCurVariableElement;
  std::function<uint32_t(uint32_t, bool, uint32_t *)> SourceGetSize;
  std::function<uint32_t(uint32_t, uint32_t *)> SourceGetCapacity;
  std::function<uint32_t(uint64_t, uint32_t)> SinkEnable;
  std::function<uint32_t(uint64_t, uint32_t)> SinkDisable;
  std::function<uint32_t(uint64_t, uint32_t)> SinkGetState;
  std::function<uint32_t(uint64_t, uint32_t, uint32_t, const void **,
                         uint32_t *)>
      SinkPeek;
  std::function<uint32_t(uint64_t, uint32_t, uint32_t)> SinkRelease;
  std::function<uint32_t(uint64_t, uint32_t, void *, uint32_t *)> SinkPop;
  std::function<uint32_t(uint64_t, uint32_t, uint32_t)> SinkSeek;
  std::function<uint32_t(uint64_t, uint32_t, uint32_t *)> SinkGetOffset;
  std::function<uint32_t(uint64_t, uint32_t, uint32_t *)>
      SinkGetHeadVariableElementSize;
};

// This class is used to provide the implementation details for the above class.
// Classes can inherit and override any of its functions to provide new
// implementations for the APIs.
class ChreApiDataFlowFunctionsImpl {
 public:
  static uint32_t CreateAsync(uint32_t sinkDomains,
                              uint64_t minAverageWriteIntervalNs,
                              uint32_t maxAverageWriteBandwidthBytesPerSecond,
                              uint32_t sinkPermissions, uint32_t elementSize,
                              uint32_t alignment, uint32_t minElementCount,
                              uint32_t maxElementCount, const char *name,
                              uint32_t *dataFlowId);
  static uint32_t Destroy(uint32_t dataFlowId);
  static uint32_t SourceAddSinkAsync(
      uint64_t hubId, uint64_t endpointId, uint32_t dataFlowId,
      const struct chreDataFlowSinkPolicy *sinkPolicy);
  static uint32_t SourceAddSinkOverSessionAsync(
      uint64_t hubId, uint64_t endpointId, uint32_t dataFlowId,
      const struct chreDataFlowSinkPolicy *sinkPolicy, void *message,
      size_t messageSize, uint32_t messageType, uint16_t sessionId,
      uint32_t messagePermissions, chreMessageFreeFunction *freeCallback);
  static uint32_t SourceConfigureSink(
      uint64_t hubId, uint64_t endpointId, uint32_t dataFlowId,
      const struct chreDataFlowSinkPolicy *sinkPolicy);
  static uint32_t SourceReserve(uint32_t dataFlowId, uint32_t numBytes,
                                void **data, uint32_t *reservedBytes);
  static uint32_t SourceCommit(uint32_t dataFlowId, uint32_t numBytes);
  static uint32_t SourcePush(uint32_t dataFlowId, const void *data,
                             uint32_t numBytes, bool allOrNothing,
                             uint32_t *numberOfBytesPushed);
  static uint32_t SourceTruncateCurVariableElement(uint32_t dataFlowId,
                                                   uint32_t size);
  static uint32_t SourceGetSize(uint32_t dataFlowId, bool includeReserved,
                                uint32_t *size);
  static uint32_t SourceGetCapacity(uint32_t dataFlowId, uint32_t *capacity);
  static uint32_t SinkEnable(uint64_t hubId, uint32_t dataFlowId);
  static uint32_t SinkDisable(uint64_t hubId, uint32_t dataFlowId);
  static uint32_t SinkGetState(uint64_t hubId, uint32_t dataFlowId);
  static uint32_t SinkPeek(uint64_t hubId, uint32_t dataFlowId,
                           uint32_t numRequestedBytes, const void **data,
                           uint32_t *numBytes);
  static uint32_t SinkRelease(uint64_t hubId, uint32_t dataFlowId,
                              uint32_t numBytes);
  static uint32_t SinkPop(uint64_t hubId, uint32_t dataFlowId, void *data,
                          uint32_t *numBytes);
  static uint32_t SinkSeek(uint64_t hubId, uint32_t dataFlowId,
                           uint32_t offset);
  static uint32_t SinkGetOffset(uint64_t hubId, uint32_t dataFlowId,
                                uint32_t *offset);
  static uint32_t SinkGetHeadVariableElementSize(uint64_t hubId,
                                                 uint32_t dataFlowId,
                                                 uint32_t *size);
};

}  // namespace lbs::contexthub

#endif  // LOCATION_LBS_CONTEXTHUB_TEST_SUITE_CHRE_FAKE_API_CHRE_API_DATA_FLOW_FAKE_H_
