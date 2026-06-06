#
# Chre Reliable Message Test Makefile
#

# Nanoapp Configuration ########################################################

RELIABLE_MESSAGE_PATH = $(CHRE_PREFIX)/apps/test/common/chre_reliable_message_test

# Source Code ##################################################################

STATIC_TEST_NANOAPP_SRCS += $(RELIABLE_MESSAGE_PATH)/src/chre_reliable_message_test.cc
STATIC_TEST_NANOAPP_SRCS += $(RELIABLE_MESSAGE_PATH)/src/chre_reliable_message_test_manager.cc

# Includes
COMMON_CFLAGS += -I$(RELIABLE_MESSAGE_PATH)/inc
