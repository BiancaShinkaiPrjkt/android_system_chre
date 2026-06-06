#
# Endpoint Echo Test Nanoapp Makefile
#
# Nanoapp Configuration ########################################################

ENDPOINT_ECHO_TEST_PATH = $(CHRE_PREFIX)/apps/test/common/endpoint_echo_test
CHRE_PREFIX_EXTERNAL = $(ANDROID_BUILD_TOP)/external

# Compiler Flags ###############################################################
COMMON_CFLAGS += -DNANOAPP_MINIMUM_LOG_LEVEL=CHRE_LOG_LEVEL_DEBUG
COMMON_CFLAGS += -DCHRE_ASSERTIONS_ENABLED

# Source Code ##################################################################

STATIC_TEST_NANOAPP_SRCS += $(ENDPOINT_ECHO_TEST_PATH)/src/endpoint_echo_test_manager.cc
STATIC_TEST_NANOAPP_SRCS += $(ENDPOINT_ECHO_TEST_PATH)/src/endpoint_echo_test.cc
STATIC_TEST_NANOAPP_SRCS += $(CHRE_PREFIX)/util/nanoapp/data_flow_manager.cc
STATIC_TEST_NANOAPP_SRCS += $(CHRE_PREFIX)/util/nanoapp/data_flow_sink.cc
STATIC_TEST_NANOAPP_SRCS += $(CHRE_PREFIX)/util/nanoapp/data_flow_source.cc

# Protobuf Sources #############################################################

NANOPB_INCLUDES += $(PROTOBUF_DIR)/src
NANOPB_INCLUDES += $(CHRE_API_TEST_PATH)/rpc

# Includes
COMMON_CFLAGS += -I$(ENDPOINT_ECHO_TEST_PATH)/inc
COMMON_CFLAGS += -I$(NANOPB_PREFIX)

PW_RPC_SRCS += $(PROTOBUF_DIR)/src/google/protobuf/empty.proto
PW_RPC_SRCS += $(ENDPOINT_ECHO_TEST_PATH)/rpc/endpoint_echo_test.proto