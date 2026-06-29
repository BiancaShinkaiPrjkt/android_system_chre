#
# Chre Audio Concurrency Test Makefile
#

# Nanoapp Configuration ########################################################

AUDIO_CONCURRENCY_PATH = $(CHRE_PREFIX)/apps/test/common/chre_audio_concurrency_test

# Source Code ##################################################################

TEST_NANOAPP_SRCS += $(AUDIO_CONCURRENCY_PATH)/src/chre_audio_concurrency_test.cc
TEST_NANOAPP_SRCS += $(AUDIO_CONCURRENCY_PATH)/src/chre_audio_concurrency_test_manager.cc

# Includes
COMMON_CFLAGS += -I$(AUDIO_CONCURRENCY_PATH)/inc
