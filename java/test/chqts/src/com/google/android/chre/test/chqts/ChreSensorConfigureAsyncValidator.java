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

package com.google.android.chre.test.chqts;

import static com.google.common.truth.Truth.assertWithMessage;

import android.hardware.location.ContextHubClient;
import android.hardware.location.ContextHubClientCallback;
import android.hardware.location.ContextHubInfo;
import android.hardware.location.ContextHubManager;
import android.hardware.location.NanoAppBinary;
import android.hardware.location.NanoAppState;
import android.util.Log;

import com.google.android.utils.chre.ChreApiTestUtil;
import com.google.android.utils.chre.ChreTestUtil;
import com.google.android.utils.chre.pigweed.ChreRpcClient;

import org.junit.Assume;

import java.util.List;
import java.util.concurrent.atomic.AtomicBoolean;

import dev.chre.rpc.proto.ChreApiTest;
import dev.chre.rpc.proto.ChreApiTestSensors;
import dev.pigweed.pw_rpc.Service;

public class ChreSensorConfigureAsyncValidator extends ContextHubClientCallback {
    private static final String TAG = "ChreSensorConfigureAsyncValidator";

    private static final int CHRE_SENSOR_CAPABILITIES_CONFIGURE_ASYNC = 1 << 0;

    private static final int CHRE_SENSOR_TYPE_ACCELEROMETER = 1;
    // RAW_POWER_ON | RAW_REPORT_CONTINUOUS
    private static final int CHRE_SENSOR_CONFIGURE_MODE_CONTINUOUS = 3;
    private static final int CHRE_SENSOR_CONFIGURE_MODE_DONE = 0;

    private static final long CHRE_SENSOR_INTERVAL_DEFAULT = -1L;
    private static final long CHRE_SENSOR_LATENCY_DEFAULT = -1L;

    private static final long SENSOR_INTERVAL_NS = 20000000L; // 20ms (50Hz)
    private static final long SENSOR_LATENCY_NS = 0L;

    private final ContextHubManager mContextHubManager;
    private final ContextHubInfo mContextHub;
    private final NanoAppBinary mChreApiTestBinary;
    private final NanoAppBinary mChreApiTestSensorsBinary;
    private final boolean mIsStatic;

    private final AtomicBoolean mChreReset = new AtomicBoolean(false);

    public ChreSensorConfigureAsyncValidator(ContextHubManager manager, ContextHubInfo info) {
        mContextHubManager = manager;
        mContextHub = info;
        mChreApiTestBinary = null;
        mChreApiTestSensorsBinary = null;
        mIsStatic = true;
    }

    public ChreSensorConfigureAsyncValidator(ContextHubManager manager, ContextHubInfo info,
                                             NanoAppBinary apiTestBinary,
                                             NanoAppBinary apiTestSensorsBinary) {
        mContextHubManager = manager;
        mContextHub = info;
        mChreApiTestBinary = apiTestBinary;
        mChreApiTestSensorsBinary = apiTestSensorsBinary;
        mIsStatic = false;
    }

    @Override
    public void onHubReset(ContextHubClient client) {
        mChreReset.set(true);
    }

    /**
     * Validates the sensor asynchronous configuration.
     */
    public void validate() throws Exception {
        Assume.assumeTrue(
                "Device does not support CHRE_SENSOR_CAPABILITIES_CONFIGURE_ASYNC",
                checkCapabilities());

        // Load chre_api_test_sensors since capabilities exist
        if (!mIsStatic) {
            ChreTestUtil.loadNanoAppAssertSuccess(
                    mContextHubManager, mContextHub, mChreApiTestSensorsBinary);
        } else {
            ChreTestUtil.assertNanoAppLoaded(mContextHubManager, mContextHub,
                    ContextHubChreApiTestExecutor.CHRE_API_TEST_SENSORS_NANOAPP_ID);
        }

        long sensorsTestId = mIsStatic
                ? ContextHubChreApiTestExecutor.CHRE_API_TEST_SENSORS_NANOAPP_ID
                : mChreApiTestSensorsBinary.getNanoAppId();
        Service chreApiSensorsService = ChreApiTestUtil.getChreApiSensorsService();
        ChreRpcClient sensorsRpcClient = new ChreRpcClient(
                mContextHubManager, mContextHub, sensorsTestId,
                List.of(chreApiSensorsService), this);

        try {
            runAsyncConfigureTest(sensorsRpcClient, CHRE_SENSOR_TYPE_ACCELEROMETER);
        } finally {
            sensorsRpcClient.close();
            if (!mIsStatic) {
                ChreTestUtil.unloadNanoAppAssertSuccess(
                        mContextHubManager, mContextHub,
                        mChreApiTestSensorsBinary.getNanoAppId());
            }
        }

        if (mChreReset.get()) {
            assertWithMessage("CHRE reset during the test").fail();
        }
    }

    private boolean checkCapabilities() throws Exception {
        // Load chre_api_test first to check capabilities
        if (!mIsStatic) {
            ChreTestUtil.loadNanoAppAssertSuccess(
                    mContextHubManager, mContextHub, mChreApiTestBinary);
        } else {
            if (!isNanoAppLoaded(ContextHubChreApiTestExecutor.CHRE_API_TEST_NANOAPP_ID)) {
                Log.w(TAG, "Static nanoapp 0x"
                        + Long.toHexString(ContextHubChreApiTestExecutor.CHRE_API_TEST_NANOAPP_ID)
                        + " not found on Context Hub");
                return false;
            }
        }

        long apiTestId = mIsStatic
                ? ContextHubChreApiTestExecutor.CHRE_API_TEST_NANOAPP_ID
                : mChreApiTestBinary.getNanoAppId();
        Service chreApiService = ChreApiTestUtil.getChreApiService();
        ChreRpcClient apiRpcClient = new ChreRpcClient(
                mContextHubManager, mContextHub, apiTestId,
                List.of(chreApiService), this);

        long capFlags = 0;
        try {
            // TODO(b/528391111): Consider extending ChreRpcClient for each RPC nanoapp (e.g.
            // ChreApiRpcClient) to avoid raw API invocations in every RPC call and
            // make the test code less verbose.
            ChreApiTest.Capabilities capabilities =
                    ChreApiTestUtil.callUnaryRpcMethodSync(
                            apiRpcClient,
                            "chre.rpc.ChreApiTestService.ChreSensorGetCapabilities");
            assertWithMessage("Failed to get sensor capabilities").that(capabilities).isNotNull();
            capFlags = capabilities.getCapabilities();
            Log.i(TAG, "CHRE sensor capabilities: " + capFlags);
        } finally {
            apiRpcClient.close();
            if (!mIsStatic) {
                ChreTestUtil.unloadNanoAppAssertSuccess(
                        mContextHubManager, mContextHub,
                        mChreApiTestBinary.getNanoAppId());
            }
        }

        return (capFlags & CHRE_SENSOR_CAPABILITIES_CONFIGURE_ASYNC) != 0;
    }

    private boolean isNanoAppLoaded(long nanoAppId) {
        List<NanoAppState> stateList =
                ChreTestUtil.queryNanoAppsAssertSuccess(mContextHubManager, mContextHub);
        for (NanoAppState state : stateList) {
            if (state.getNanoAppId() == nanoAppId) {
                return true;
            }
        }
        return false;
    }

    private void runAsyncConfigureTest(ChreRpcClient rpcClient, int sensorType) throws Exception {
        Log.i(TAG, "Starting async configure validation for sensor type " + sensorType);

        // Find default sensor
        ChreApiTestSensors.ChreSensorFindDefaultSensorOutput findOutput =
                ChreApiTestUtil.chreSensorFindDefault(rpcClient, sensorType);

        assertWithMessage("Failed to call ChreSensorFindDefault").that(findOutput).isNotNull();
        Assume.assumeTrue("Default sensor (type " + sensorType + ") not found",
                          findOutput.getFoundSensor());
        int sensorHandle = findOutput.getSensorHandle();
        Log.i(TAG, "Found default sensor (type " + sensorType + ") with handle " + sensorHandle);

        // Trigger configure sync to enable
        Log.i(TAG, "Triggering configure sync to enable continuous mode (sensorHandle: "
                + sensorHandle + ")");
        configureSensorSyncAssertSuccess(
                rpcClient,
                sensorHandle,
                CHRE_SENSOR_CONFIGURE_MODE_CONTINUOUS,
                SENSOR_INTERVAL_NS,
                SENSOR_LATENCY_NS);
        Log.i(TAG, "Successfully configured sensor to continuous mode");

        // Now disable the sensor synchronously
        Log.i(TAG, "Triggering configure sync to disable (sensorHandle: " + sensorHandle + ")");
        configureSensorSyncAssertSuccess(
                rpcClient,
                sensorHandle,
                CHRE_SENSOR_CONFIGURE_MODE_DONE,
                CHRE_SENSOR_INTERVAL_DEFAULT,
                CHRE_SENSOR_LATENCY_DEFAULT);
        Log.i(TAG, "Successfully configured sensor to done/disabled mode");
    }

    private void configureSensorSyncAssertSuccess(
            ChreRpcClient rpcClient,
            int sensorHandle,
            int mode,
            long intervalNs,
            long latencyNs) throws Exception {
        ChreApiTestSensors.ChreSensorConfigureCompleteEvent event =
                ChreApiTestUtil.chreSensorConfigureSync(
                        rpcClient,
                        sensorHandle,
                        mode,
                        intervalNs,
                        latencyNs);

        assertWithMessage("Failed to call ChreSensorConfigureSync or timed out")
                .that(event).isNotNull();
        assertWithMessage("CHRE_EVENT_SENSOR_CONFIGURE_COMPLETE reported error code "
                        + event.getErrorCode())
                .that(event.getErrorCode() == 0).isTrue();
    }
}
