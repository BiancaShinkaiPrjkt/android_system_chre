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

#pragma once

#include <cstdint>

#include "chre/util/nanoapp/data_flow_sink.h"
#include "chre/util/status.h"
#include "chre_api/chre.h"
#include "pw_result/result.h"
#include "pw_span/span.h"
#include "pw_status/status.h"

namespace chre {

template <typename ElementType>
pw::Result<DataFlowSink<ElementType>> DataFlowSink<ElementType>::create(
    const chreDataFlowSinkInfo &info, DataFlowSinkCallback &callback) {
  if (info.elementSize != sizeof(ElementType) ||
      info.alignment != alignof(ElementType)) {
    return pw::Status::FailedPrecondition();
  }
  uint32_t status = chreDataFlowSinkEnable(info.hubId, info.dataFlowId);
  if (status == CHRE_STATUS_OK) {
    return DataFlowSink<ElementType>(info.hubId, info.dataFlowId, callback);
  }
  return toPwStatus(status);
}

template <typename ElementType>
pw::Result<ElementType> DataFlowSink<ElementType>::pop() const {
  if (mDataFlowId == CHRE_DATA_FLOW_ID_INVALID) {
    return pw::Status::NotFound();
  }
  ElementType element;
  uint32_t numBytes = sizeof(ElementType);
  uint32_t status =
      chreDataFlowSinkPop(mHubId, mDataFlowId, &element, &numBytes);
  if (status == CHRE_STATUS_OK) {
    return element;
  }
  return toPwStatus(status);
}

template <typename ElementType>
pw::Status DataFlowSink<ElementType>::pop(
    pw::span<ElementType> elements) const {
  if (mDataFlowId == CHRE_DATA_FLOW_ID_INVALID) {
    return pw::Status::NotFound();
  }
  uint32_t numBytes = elements.size_bytes();
  return toPwStatus(
      chreDataFlowSinkPop(mHubId, mDataFlowId, elements.data(), &numBytes));
}

template <typename ElementType>
pw::Result<pw::span<const ElementType>> DataFlowSink<ElementType>::peek(
    uint32_t numElements) const {
  if (mDataFlowId == CHRE_DATA_FLOW_ID_INVALID) {
    return pw::Status::NotFound();
  }
  const void *data = nullptr;
  uint32_t numBytes = 0;
  uint32_t status = chreDataFlowSinkPeek(
      mHubId, mDataFlowId, numElements * sizeof(ElementType), &data, &numBytes);
  if (status == CHRE_STATUS_OK) {
    return pw::span<const ElementType>(static_cast<const ElementType *>(data),
                                       numBytes / sizeof(ElementType));
  }
  return toPwStatus(status);
}

template <typename ElementType>
pw::Status DataFlowSink<ElementType>::release(uint32_t numElements) const {
  if (mDataFlowId == CHRE_DATA_FLOW_ID_INVALID) {
    return pw::Status::NotFound();
  }
  uint32_t status = chreDataFlowSinkRelease(mHubId, mDataFlowId,
                                            numElements * sizeof(ElementType));
  return toPwStatus(status);
}

template <typename ElementType>
pw::Status DataFlowSink<ElementType>::seek(uint32_t offsetElements) const {
  if (mDataFlowId == CHRE_DATA_FLOW_ID_INVALID) {
    return pw::Status::NotFound();
  }
  uint32_t status = chreDataFlowSinkSeek(mHubId, mDataFlowId,
                                         offsetElements * sizeof(ElementType));
  return toPwStatus(status);
}

template <typename ElementType>
pw::Result<uint32_t> DataFlowSink<ElementType>::getOffset() const {
  if (mDataFlowId == CHRE_DATA_FLOW_ID_INVALID) {
    return pw::Status::NotFound();
  }
  uint32_t offset = 0;
  uint32_t status = chreDataFlowSinkGetOffset(mHubId, mDataFlowId, &offset);
  if (status == CHRE_STATUS_OK) {
    return offset / sizeof(ElementType);
  }
  return toPwStatus(status);
}

inline pw::Result<VariableDataFlowSink> VariableDataFlowSink::create(
    const chreDataFlowSinkInfo &info, DataFlowSinkCallback &callback) {
  if (info.elementSize != CHRE_DATA_FLOW_ELEMENT_SIZE_VARIABLE) {
    return pw::Status::FailedPrecondition();
  }
  uint32_t status = chreDataFlowSinkEnable(info.hubId, info.dataFlowId);
  if (status == CHRE_STATUS_OK) {
    return VariableDataFlowSink(info.hubId, info.dataFlowId, callback);
  }
  return toPwStatus(status);
}

inline pw::Result<uint32_t> VariableDataFlowSink::getHeadSize() const {
  if (mDataFlowId == CHRE_DATA_FLOW_ID_INVALID) {
    return pw::Status::NotFound();
  }
  uint32_t size;
  uint32_t status =
      chreDataFlowSinkGetHeadVariableElementSize(mHubId, mDataFlowId, &size);
  if (status == CHRE_STATUS_OK) {
    return size;
  }
  return toPwStatus(status);
}

inline pw::Status VariableDataFlowSink::pop(pw::ByteSpan &element) const {
  if (mDataFlowId == CHRE_DATA_FLOW_ID_INVALID) {
    return pw::Status::NotFound();
  }
  uint32_t numBytes = element.size();
  uint32_t status =
      chreDataFlowSinkPop(mHubId, mDataFlowId, element.data(), &numBytes);
  if (status == CHRE_STATUS_OK) {
    element = element.first(numBytes);
  }
  return toPwStatus(status);
}

inline pw::Result<pw::ConstByteSpan> VariableDataFlowSink::peek() const {
  if (mDataFlowId == CHRE_DATA_FLOW_ID_INVALID) {
    return pw::Status::NotFound();
  }
  const void *data = nullptr;
  uint32_t numBytes = 0;
  uint32_t status =
      chreDataFlowSinkPeek(mHubId, mDataFlowId, 0, &data, &numBytes);
  if (status == CHRE_STATUS_OK) {
    return pw::ConstByteSpan(static_cast<const std::byte *>(data), numBytes);
  }
  return toPwStatus(status);
}

inline pw::Status VariableDataFlowSink::release() const {
  if (mDataFlowId == CHRE_DATA_FLOW_ID_INVALID) {
    return pw::Status::NotFound();
  }
  uint32_t status = chreDataFlowSinkRelease(mHubId, mDataFlowId, 0);
  return toPwStatus(status);
}

inline pw::Status VariableDataFlowSink::seek(uint32_t offsetBytes) const {
  if (mDataFlowId == CHRE_DATA_FLOW_ID_INVALID) {
    return pw::Status::NotFound();
  }
  uint32_t status = chreDataFlowSinkSeek(mHubId, mDataFlowId, offsetBytes);
  return toPwStatus(status);
}

inline pw::Result<uint32_t> VariableDataFlowSink::getOffset() const {
  if (mDataFlowId == CHRE_DATA_FLOW_ID_INVALID) {
    return pw::Status::NotFound();
  }
  uint32_t offset = 0;
  uint32_t status = chreDataFlowSinkGetOffset(mHubId, mDataFlowId, &offset);
  if (status == CHRE_STATUS_OK) {
    return offset;
  }
  return toPwStatus(status);
}

}  // namespace chre
