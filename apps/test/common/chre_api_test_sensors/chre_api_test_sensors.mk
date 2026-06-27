#
# CHRE API Test Sensors Nanoapp Makefile
#
# Nanoapp Configuration ########################################################

NANOAPP_PATH = $(CHRE_PREFIX)/apps/test/common/chre_api_test_sensors

# Compiler Flags ###############################################################

# Defines
COMMON_CFLAGS += -DPB_FIELD_16BIT

# Includes
COMMON_CFLAGS += -I$(NANOAPP_PATH)/inc

# Source Code ##################################################################

CHRE_API_TEST_SENSORS_SRCS += $(NANOAPP_PATH)/src/chre_api_test_sensors.cc
CHRE_API_TEST_SENSORS_SRCS += $(NANOAPP_PATH)/src/chre_api_test_sensors_manager.cc

# PW RPC Protos
NANOPB_INCLUDES += $(ANDROID_BUILD_TOP)/external/protobuf/src
NANOPB_INCLUDES += $(NANOAPP_PATH)/rpc

PW_RPC_SRCS += $(ANDROID_BUILD_TOP)/external/protobuf/src/google/protobuf/empty.proto
PW_RPC_SRCS += $(NANOAPP_PATH)/rpc/chre_api_test_sensors.proto

ifeq ($(CHRE_LOAD_STATIC_TEST_NANOAPPS), true)
STATIC_TEST_NANOAPP_SRCS += $(CHRE_API_TEST_SENSORS_SRCS)
else
COMMON_SRCS += $(CHRE_API_TEST_SENSORS_SRCS)

# Utilities
COMMON_SRCS += $(CHRE_PREFIX)/util/nanoapp/string.cc

# Defines
COMMON_CFLAGS += -DNANOAPP_MINIMUM_LOG_LEVEL=CHRE_LOG_LEVEL_DEBUG
COMMON_CFLAGS += -DCHRE_ASSERTIONS_ENABLED
endif
