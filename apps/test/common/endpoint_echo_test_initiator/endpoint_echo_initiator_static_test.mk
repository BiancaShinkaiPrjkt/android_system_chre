#
# Endpoint Echo Test Initiator Static Nanoapp Makefile
#

# Environment Checks ###########################################################
ifeq ($(CHRE_PREFIX),)
  ifneq ($(ANDROID_BUILD_TOP),)
    CHRE_PREFIX = $(ANDROID_BUILD_TOP)/system/chre
  else
    $(error "You must run 'lunch' to setup ANDROID_BUILD_TOP, or explicitly \
    define the CHRE_PREFIX environment variable to point to the CHRE root \
    directory.")
  endif
endif

# Source Code ##################################################################

ENDPOINT_ECHO_TEST_INITIATOR_PATH = $(CHRE_PREFIX)/apps/test/common/endpoint_echo_test_initiator

STATIC_TEST_NANOAPP_SRCS += $(ENDPOINT_ECHO_TEST_INITIATOR_PATH)/src/endpoint_echo_test_initiator_manager.cc
STATIC_TEST_NANOAPP_SRCS += $(ENDPOINT_ECHO_TEST_INITIATOR_PATH)/src/endpoint_echo_test_initiator.cc

# Utilities ####################################################################

# Compiler Flags ###############################################################

# Includes
COMMON_CFLAGS += -I$(ENDPOINT_ECHO_TEST_INITIATOR_PATH)/inc

# PW RPC protos ################################################################

PW_RPC_SRCS += $(PROTOBUF_DIR)/src/google/protobuf/empty.proto
PW_RPC_SRCS += $(ENDPOINT_ECHO_TEST_INITIATOR_PATH)/rpc/endpoint_echo_test_initiator.proto
