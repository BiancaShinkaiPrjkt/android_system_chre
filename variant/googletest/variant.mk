#
# Googletest-Specific Makefile
#

COMMON_CFLAGS += -Ivariant/googletest/include

# Optional Features ############################################################

CHRE_AUDIO_SUPPORT_ENABLED = true
CHRE_BLE_SUPPORT_ENABLED = true
CHRE_GNSS_SUPPORT_ENABLED = true
CHRE_SENSORS_SUPPORT_ENABLED = true
CHRE_WIFI_SUPPORT_ENABLED = true
CHRE_WIFI_NAN_SUPPORT_ENABLED = true
CHRE_WWAN_SUPPORT_ENABLED = true
CHRE_DATA_FLOW_SUPPORT_ENABLED = true
