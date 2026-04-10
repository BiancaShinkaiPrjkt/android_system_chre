#
# Chre Cross Validator Wifi Makefile
#

# Nanoapp Configuration ########################################################

CROSS_VALIDATOR_WIFI_PATH = $(CHRE_PREFIX)/apps/test/common/chre_cross_validator_wifi

# Source Code ##################################################################

CROSS_VALIDATOR_WIFI_SRCS_VAR = STATIC_TEST_NANOAPP_SRCS

STATIC_TEST_NANOAPP_SRCS += $(CROSS_VALIDATOR_WIFI_PATH)/src/chre_cross_validator_wifi.cc
STATIC_TEST_NANOAPP_SRCS += $(CROSS_VALIDATOR_WIFI_PATH)/src/chre_cross_validator_wifi_manager.cc
STATIC_TEST_NANOAPP_SRCS += $(CROSS_VALIDATOR_WIFI_PATH)/src/wifi_scan_result.cc

# Includes
COMMON_CFLAGS += -I$(CROSS_VALIDATOR_WIFI_PATH)/inc
