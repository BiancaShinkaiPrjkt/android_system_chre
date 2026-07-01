#
# Endpoint Echo Test Nanoapp Makefile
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

# Makefile Includes ############################################################

include endpoint_echo_test.mk

# Nanoapp Configuration ########################################################

NANOAPP_NAME = endpoint_echo_test
NANOAPP_ID = 0x476f6f6754000012
NANOAPP_NAME_STRING = \"Endpoint\ Echo\ Test\"
NANOAPP_VERSION = 0x00000001

# Source Code ##################################################################

COMMON_SRCS += $(CHRE_PREFIX)/util/nanoapp/data_flow_manager.cc
COMMON_SRCS += $(CHRE_PREFIX)/util/nanoapp/data_flow_sink.cc
COMMON_SRCS += $(CHRE_PREFIX)/util/nanoapp/data_flow_source.cc

# Compiler Flags ###############################################################

# Defines
COMMON_CFLAGS += -DLOG_TAG=\"[EndpointEchoTest]\"

# Makefile Includes ############################################################

include $(CHRE_PREFIX)/build/nanoapp/app.mk
