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

#include "chre/util/nanoapp/data_flow_source.h"

#include "chre/util/nanoapp/data_flow_manager.h"
#include "chre/util/status.h"
#include "chre_api/chre/data_flow.h"
#include "pw_status/status.h"

namespace chre {

DataFlowSourceBase::DataFlowSourceBase(uint32_t dataFlowId,
                                       DataFlowSourceCallback &callback)
    : mCallback(&callback), mDataFlowId(dataFlowId) {
  DataFlowManagerSingleton::get()->addSource(*this);
}

DataFlowSourceBase::DataFlowSourceBase(DataFlowSourceBase &&other) {
  replace(other);
  mCallback = other.mCallback;
  mDataFlowId = other.mDataFlowId;
  other.mDataFlowId = CHRE_DATA_FLOW_ID_INVALID;
}

DataFlowSourceBase &DataFlowSourceBase::operator=(DataFlowSourceBase &&other) {
  if (this != &other && !other.unlisted()) {
    replace(other);
    mCallback = other.mCallback;
    mDataFlowId = other.mDataFlowId;
    other.mDataFlowId = CHRE_DATA_FLOW_ID_INVALID;
  }
  return *this;
}

DataFlowSourceBase::~DataFlowSourceBase() {
  unlist();
  if (mDataFlowId != CHRE_DATA_FLOW_ID_INVALID) {
    chreDataFlowDestroy(mDataFlowId);
  }
}

pw::Status DataFlowSourceBase::addSinkAsync(
    uint64_t hubId, uint64_t endpointId,
    const chreDataFlowSinkPolicy &sinkPolicy) const {
  if (mDataFlowId == CHRE_DATA_FLOW_ID_INVALID) {
    return pw::Status::NotFound();
  }
  uint32_t status = chreDataFlowSourceAddSinkAsync(hubId, endpointId,
                                                   mDataFlowId, &sinkPolicy);
  return toPwStatus(status);
}

pw::Status DataFlowSourceBase::addSinkOverSessionAsync(
    uint64_t hubId, uint64_t endpointId,
    const chreDataFlowSinkPolicy &sinkPolicy, uint16_t sessionId,
    pw::ByteSpan message, uint32_t messageType, uint32_t messagePermissions,
    chreMessageFreeFunction *freeCallback) const {
  if (mDataFlowId == CHRE_DATA_FLOW_ID_INVALID) {
    return pw::Status::NotFound();
  }
  uint32_t status = chreDataFlowSourceAddSinkOverSessionAsync(
      hubId, endpointId, mDataFlowId, &sinkPolicy, message.data(),
      message.size(), messageType, sessionId, messagePermissions, freeCallback);
  return toPwStatus(status);
}

pw::Status DataFlowSourceBase::configureSink(
    uint64_t hubId, uint64_t endpointId,
    const chreDataFlowSinkPolicy &sinkPolicy) const {
  if (mDataFlowId == CHRE_DATA_FLOW_ID_INVALID) {
    return pw::Status::NotFound();
  }
  uint32_t status = chreDataFlowSourceConfigureSink(hubId, endpointId,
                                                    mDataFlowId, &sinkPolicy);
  return toPwStatus(status);
}

}  // namespace chre
