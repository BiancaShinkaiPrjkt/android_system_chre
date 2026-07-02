# Nearby Presence contexthub_cli Plugin

This directory contains the `libnearby_plugin` shared library, which is a plugin for the Android `contexthub_cli` host tool.

The plugin is designed to control the **Nearby Presence nanoapp** (ID: `0x476f6f676c001031`) running in the Context Hub Runtime Environment (CHRE). It enables developers to trigger and stop realistic background BLE scanning for functional verification and **power consumption measurements**.

---

## Supported Commands

### 1. `start_scan [latency_ms]`
Configures realistic Nearby BLE scan filters and starts background scanning. Accepts an optional integer argument `latency_ms` to specify the batching delay (defaults to `10000` ms if omitted).
*   **Fast Pair Filter**: Configures a Fast Pair Subsequent Pairing filter (Data Element key `9`, value is 16 bytes of `0`).
*   **Nearby Presence Filter**: Configures a Nearby Presence V0 filter (intent set to `1` / Presence).
*   **Hardware Offload**: Once received, the nanoapp automatically configures the Bluetooth controller with hardware filters for the Fast Pair Service UUID (`0xFE2C`) and Presence Service UUID (`0xFCF1`). This allows the main Application Processor (AP) to sleep while the controller filters advertisements in hardware.

### 2. `stop_scan`
Clears all active scan filters in the nanoapp.
*   **Behavior**: Sends an empty filter list (`filter_count = 0`). The nanoapp interprets this as the host no longer being interested in BLE events and disables the hardware BLE scan to save power.

---

## Build & Deploy Instructions

### 1. Set Up the Build Environment
Before building, initialize the Android build environment and select your target product (e.g., `blazer-trunk_staging-userdebug` for Pixel 10 Pro):
```bash
source build/envsetup.sh
lunch <target_product>
```

### 2. Build the Plugin
Compile the shared library using `m`:
```bash
m libnearby_plugin
```
The output binary will be located at:
`out/target/product/<device_name>/vendor/lib64/libnearby_plugin.so`

### 3. Deploy to the Device
Ensure your device is rooted and `/vendor` is remounted as read-write:
```bash
adb root
adb remount
# (If remount requires a reboot, run: adb reboot && adb wait-for-device && adb root && adb remount)
```
If the plugin directory does not exist on the device, create it, then push the library:
```bash
adb shell mkdir -p /vendor/lib64/contexthub_cli_plugins/
adb push out/target/product/<device_name>/vendor/lib64/libnearby_plugin.so /vendor/lib64/contexthub_cli_plugins/
```

---

## Usage & Expected Output

### 1. Verify the Plugin is Loaded
Run `listPlugins` to verify that `contexthub_cli` successfully detects the plugin:
```bash
adb shell /vendor/bin/contexthub_cli listPlugins
```
**Expected Output:**
```
Plugin [1] /vendor/lib64/contexthub_cli_plugins/libnearby_plugin.so
  Endpoint ID: 0x476f6f676c001031
  Supported commands:
    start_scan [latency_ms]
      Configure realistic Nearby BLE filters and start scanning.
      Optional latency_ms sets batching delay (default: 10000).
    stop_scan
      Clear filters and stop scanning.
```

### 2. Start Scanning
Run the `start_scan` command (optionally specifying custom latency in milliseconds):
```bash
# Default 10s batching latency
adb shell /vendor/bin/contexthub_cli runPlugin 1 start_scan

# Custom 500ms batching latency
adb shell /vendor/bin/contexthub_cli runPlugin 1 start_scan 500
```
**Expected Terminal Output:**
```
Auto-registering endpoint hub...
Starting executing plugin handle 1
Sent Nearby BLE filters to Nearby nanoapp. Waiting for acknowledgment...
Received a message (PID 5155)!
   From: 0x476f6f676c001031
     To: 0x1
   Body: (type 1 size 3) 0x060000

Nearby nanoapp acknowledged filter config: Success. Scanning should start.
Finished executing plugin handle: 1
```

**Expected Logcat Output (`adb logcat | grep -E "NEARBY|CHRE"`):**
Verify that the Bluetooth controller successfully enabled the scan in hardware (nextState=8 for scan enable):
```
CHRE    : Parsed nanoapp message from host: app ID 0x476f6f676c001031 msgType 3 payload size 40
CHRE    : [NEARBY][APP_MANAGER] Acknowledge filter config.
CHRE    : [NEARBY][APP_MANAGER] Succeeded to acknowledge Filter update
CHRE    : HCI Command Complete for OpCode fd57 status=0 nextState=1 (Configured hardware filters)
CHRE    : HCI Command Complete for OpCode 2041 status=0 nextState=7 (Set Scan Parameters)
CHRE    : HCI Command Complete for OpCode 2042 status=0 nextState=8 (LE Scan Enabled -> ACTIVE)
```

### 3. Stop Scanning
Run the `stop_scan` command:
```bash
adb shell /vendor/bin/contexthub_cli runPlugin 1 stop_scan
```
**Expected Terminal Output:**
```
Auto-registering endpoint hub...
Starting executing plugin handle 1
Cleared filters. Waiting for acknowledgment...
Received a message (PID 5163)!
   From: 0x476f6f676c001031
     To: 0x1
   Body: (type 1 size 3) 0x060000

Nearby nanoapp acknowledged filter config: Success. Scanning should stop.
Finished executing plugin handle: 1
```

**Expected Logcat Output:**
Verify that the Bluetooth controller disabled the scan (nextState=1 for scan enable) and cleared filters:
```
CHRE    : Parsed nanoapp message from host: app ID 0x476f6f676c001031 msgType 3 payload size 0
CHRE    : [NEARBY][APP_MANAGER] Acknowledge filter config.
CHRE    : [NEARBY][APP_MANAGER] Succeeded to acknowledge Filter update
CHRE    : HCI Command Complete for OpCode 2042 status=0 nextState=1 (LE Scan Disabled -> INACTIVE)
CHRE    : HCI Command Complete for OpCode fd57 status=0 nextState=1 (Hardware filters cleared)
```

