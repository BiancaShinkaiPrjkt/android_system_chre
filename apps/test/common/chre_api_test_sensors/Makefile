#
# CHRE API Test Sensors Nanoapp Makefile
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

include chre_api_test_sensors.mk

# Nanoapp Configuration ########################################################

NANOAPP_NAME = chre_api_test_sensors
NANOAPP_ID = 0x476f6f6754000017
NANOAPP_NAME_STRING = \"CHRE\ API\ Test\ Sensors\"
NANOAPP_VERSION = 0x00000001

# Compiler Flags ###############################################################

# Defines
COMMON_CFLAGS += -DLOG_TAG=\"[ChreApiTestSensors]\"

# Makefile Includes ############################################################

include $(CHRE_PREFIX)/build/nanoapp/app.mk
