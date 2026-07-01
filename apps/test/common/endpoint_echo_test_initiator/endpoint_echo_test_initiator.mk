#
# Endpoint Echo Test Initiator Nanoapp Makefile
#

# Nanoapp Configuration ########################################################

NANOAPP_PATH = $(CHRE_PREFIX)/apps/test/common/endpoint_echo_test_initiator

# Source Code ##################################################################

COMMON_SRCS += $(NANOAPP_PATH)/src/endpoint_echo_test_initiator_manager.cc
COMMON_SRCS += $(NANOAPP_PATH)/src/endpoint_echo_test_initiator.cc

# Utilities ####################################################################

# Compiler Flags ###############################################################

# Defines
COMMON_CFLAGS += -DNANOAPP_MINIMUM_LOG_LEVEL=CHRE_LOG_LEVEL_DEBUG
COMMON_CFLAGS += -DCHRE_ASSERTIONS_ENABLED

# Includes
COMMON_CFLAGS += -I$(NANOAPP_PATH)/inc

# PW RPC protos ################################################################

PW_RPC_SRCS = $(NANOAPP_PATH)/rpc/endpoint_echo_test_initiator.proto
PW_RPC_SRCS += $(ANDROID_BUILD_TOP)/external/protobuf/src/google/protobuf/empty.proto
