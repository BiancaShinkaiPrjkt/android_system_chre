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

#include "chre/util/nanoapp/data_flow_sink.h"

#include "chre/util/nanoapp/data_flow_manager.h"
#include "chre/util/status.h"
#include "chre_api/chre/data_flow.h"
#include "pw_status/status.h"

namespace chre {

DataFlowSinkBase::DataFlowSinkBase(uint64_t hubId, uint32_t dataFlowId,
                                   DataFlowSinkCallback &callback)
    : mCallback(&callback), mHubId(hubId), mDataFlowId(dataFlowId) {
  DataFlowManagerSingleton::get()->addSink(*this);
}

DataFlowSinkBase::DataFlowSinkBase(DataFlowSinkBase &&other) {
  replace(other);
  mCallback = other.mCallback;
  mHubId = other.mHubId;
  mDataFlowId = other.mDataFlowId;
  other.mDataFlowId = CHRE_DATA_FLOW_ID_INVALID;
}

DataFlowSinkBase &DataFlowSinkBase::operator=(DataFlowSinkBase &&other) {
  if (this != &other && !other.unlisted()) {
    replace(other);
    mCallback = other.mCallback;
    mHubId = other.mHubId;
    mDataFlowId = other.mDataFlowId;
    other.mDataFlowId = CHRE_DATA_FLOW_ID_INVALID;
  }
  return *this;
}

DataFlowSinkBase::~DataFlowSinkBase() {
  unlist();
  if (mDataFlowId != CHRE_DATA_FLOW_ID_INVALID) {
    chreDataFlowSinkDisable(mHubId, mDataFlowId);
  }
}

pw::Status DataFlowSinkBase::getState() const {
  if (mDataFlowId == CHRE_DATA_FLOW_ID_INVALID) {
    return pw::Status::NotFound();
  }
  uint32_t status = chreDataFlowSinkGetState(mHubId, mDataFlowId);
  return toPwStatus(status);
}

}  // namespace chre
