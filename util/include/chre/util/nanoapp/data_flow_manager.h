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

#include "chre/util/nanoapp/data_flow_source.h"
#include "chre/util/non_copyable.h"
#include "chre/util/singleton.h"
#include "pw_containers/intrusive_list.h"

namespace chre {

/** Manages data flow source and sink instances for a nanoapp. */
class DataFlowManager : public NonCopyable {
 public:
  DataFlowManager() = default;
  ~DataFlowManager();

  /**
   * Handles a nanoapp event if it is related to data flows.
   *
   * @param eventType The type of the event.
   * @param eventData The data associated with the event.
   * @return true if the event is a data flow event and was handled by
   * DataFlowManager, false otherwise.
   */
  bool handleDataFlowEvent(uint16_t eventType, const void *eventData);

 private:
  friend class DataFlowSourceBase;

  /** Adds a data flow source to the manager. */
  void addSource(DataFlowSourceBase &source);

  /** Finds a data flow source given its id. */
  DataFlowSourceBase *findSource(uint32_t dataFlowId);

  /** List of data flow sources managed by this instance. */
  pw::containers::future::IntrusiveList<DataFlowSourceBase> mSources;
};

/**
 * Singleton instance of DataFlowManager. Should be initialized in
 * nanoappStart() and destroyed in nanoappEnd().
 */
using DataFlowManagerSingleton = Singleton<DataFlowManager>;

}  // namespace chre
