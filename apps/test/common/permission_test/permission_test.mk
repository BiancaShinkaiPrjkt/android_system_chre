#
# Permission Test Nanoapp Makefile
#

# Nanoapp Configuration ########################################################

PERMISSION_TEST_PATH = $(CHRE_PREFIX)/apps/test/common/permission_test

# Source Code ##################################################################

STATIC_TEST_NANOAPP_SRCS += $(PERMISSION_TEST_PATH)/src/permission_test.cc
