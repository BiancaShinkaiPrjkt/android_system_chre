#
# Chre Api Concurrency Test Makefile
#

# Nanoapp Configuration ########################################################

CHRE_API_TEST_PATH = $(CHRE_PREFIX)/apps/test/common/chre_api_test
CHRE_API_TEST_PATH2 = $(CHRE_PREFIX)/apps/test/common/chre_api_test2
CHRE_PREFIX_EXTERNAL = $(ANDROID_BUILD_TOP)/external

# Source Code ##################################################################

STATIC_TEST_NANOAPP_SRCS += $(CHRE_API_TEST_PATH)/src/chre_api_test_manager.cc
STATIC_TEST_NANOAPP_SRCS += $(CHRE_API_TEST_PATH)/src/chre_api_test_service.cc
STATIC_TEST_NANOAPP_SRCS += $(CHRE_API_TEST_PATH)/src/chre_api_test.cc
STATIC_TEST_NANOAPP_SRCS += $(CHRE_API_TEST_PATH2)/src/chre_api_test2.cc


# Protobuf Sources #############################################################

PROTOBUF_DIR = $(ANDROID_BUILD_TOP)/external/protobuf

NANOPB_INCLUDES += $(PROTOBUF_DIR)/src
NANOPB_INCLUDES += $(CHRE_API_TEST_PATH)/rpc
NANOPB_INCLUDES += $(CHRE_PREFIX)/
NANOPB_INCLUDES += $(CHRE_PREFIX)/core/
COMMON_CFLAGS += -I$(CHRE_API_TEST_PATH)/inc

PW_RPC_SRCS += $(PROTOBUF_DIR)/src/google/protobuf/empty.proto

PW_RPC_SRCS += $(CHRE_API_TEST_PATH)/rpc/chre_api_test.proto