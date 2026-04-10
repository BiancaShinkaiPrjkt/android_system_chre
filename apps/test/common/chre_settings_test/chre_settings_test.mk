#
# Chre Settings Test Makefile
#

# Nanoapp Configuration ########################################################

CHRE_SETTINGS_TEST_PATH = $(CHRE_PREFIX)/apps/test/common/chre_settings_test

# Source Code ##################################################################

STATIC_TEST_NANOAPP_SRCS += $(CHRE_SETTINGS_TEST_PATH)/src/chre_settings_test.cc
STATIC_TEST_NANOAPP_SRCS += $(CHRE_SETTINGS_TEST_PATH)/src/chre_settings_test_manager.cc

# Includes
COMMON_CFLAGS += -I$(CHRE_SETTINGS_TEST_PATH)/inc
