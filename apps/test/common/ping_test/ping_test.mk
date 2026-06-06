#
# Ping Test Makefile
#

# Nanoapp Configuration ########################################################

PING_TEST_PATH = $(CHRE_PREFIX)/apps/test/common/ping_test

# Source Code ##################################################################

STATIC_TEST_NANOAPP_SRCS += $(PING_TEST_PATH)/src/ping_test.cc
