#
# Chre Cross Validator WWAN Makefile
#

# Nanoapp Configuration ########################################################

CROSS_VALIDATOR_WWAN_PATH = $(CHRE_PREFIX)/apps/test/common/chre_cross_validator_wwan

# Source Code ##################################################################

STATIC_TEST_NANOAPP_SRCS += $(CROSS_VALIDATOR_WWAN_PATH)/src/chre_cross_validator_wwan.cc
STATIC_TEST_NANOAPP_SRCS += $(CROSS_VALIDATOR_WWAN_PATH)/src/chre_cross_validator_wwan_manager.cc

# Includes
COMMON_CFLAGS += -I$(CROSS_VALIDATOR_WWAN_PATH)/inc

# Protobuf Sources #############################################################

NANOPB_SRCS += $(CROSS_VALIDATOR_WWAN_PATH)/../proto/chre_cross_validation_wwan.proto
NANOPB_INCLUDES = $(CROSS_VALIDATOR_WWAN_PATH)/../proto