#
# Chre Cross Validator Sensor Makefile
#

# Nanoapp Configuration ########################################################

CHRE_CROSS_VALIDATOR_SENSOR_PATH = $(CHRE_PREFIX)/apps/test/common/chre_cross_validator_sensor

# Source Code ##################################################################

STATIC_TEST_NANOAPP_SRCS += $(CHRE_CROSS_VALIDATOR_SENSOR_PATH)/src/chre_cross_validator_sensor.cc
STATIC_TEST_NANOAPP_SRCS += $(CHRE_CROSS_VALIDATOR_SENSOR_PATH)/src/chre_cross_validator_sensor_manager.cc

# Includes
COMMON_CFLAGS += -I$(CHRE_CROSS_VALIDATOR_SENSOR_PATH)/inc
