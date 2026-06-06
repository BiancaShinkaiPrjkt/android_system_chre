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

#include <aidl/android/hardware/contexthub/Message.h>
#include <aidl/android/hardware/motioncontext/MotionEvent.h>
#include <aidl/android/hardware/motioncontext/MotionState.h>
#include <aidl/android/hardware/motioncontext/MotionSubscription.h>
#include <unimoc.pb.h>

namespace aidl::android::hardware::motioncontext::util {

// Utilities for creating and parsing messages to be sent to and received from
// the nanoapp, translating between aidl hal definitions and unimoc proto
// formats.

// Generates enable/disable messages to send to the nanoapp.
::aidl::android::hardware::contexthub::Message
createEnableMotionContextMessage();
::aidl::android::hardware::contexthub::Message
createDisableMotionContextMessage();

// Generates a subscription request message to send to the nanoapp based on the
// provided aidl-based MotionSubscription subscriptions, client id, and cookie.
::aidl::android::hardware::contexthub::Message
createMotionSubscriptionRequestMessage(
    const std::vector<MotionSubscription> &in_subscriptions, int32_t client_id,
    int32_t in_cookie);

// Parses MotionEventCallback messages received from the nanoapp.
// Returns true if the message is a MotionEventCallback and the callback is
// successfully parsed, otherwise false.
bool parseMotionEventCallback(
    const ::aidl::android::hardware::contexthub::Message &message,
    unimoc::MotionEventCallback *callback);

// Parses MotionContextErrorCallback messages received from the nanoapp.
// Returns true if the message is a MotionContextErrorCallback and the callback
// successfully parsed, otherwise false.
bool parseMotionContextErrorCallback(
    const ::aidl::android::hardware::contexthub::Message &message,
    unimoc::MotionContextErrorCallback *callback);

// Converts a unimoc::MotionEvent to an aidl-based MotionEvent for client
// delivery.
::aidl::android::hardware::motioncontext::MotionEvent convertToAidlMotionEvent(
    const unimoc::MotionEvent &unimoc_event);

}  // namespace aidl::android::hardware::motioncontext::util