#
# Endpoint Echo Test Initiator Nanoapp Makefile
#

# Makefile Includes ############################################################

include endpoint_echo_test_initiator.mk

# Nanoapp Configuration ########################################################

NANOAPP_NAME = endpoint_echo_test_initiator
NANOAPP_ID = 0x476f6f6754000014
NANOAPP_NAME_STRING = \"Endpoint\ Echo\ Test\ Initiator\"
NANOAPP_VERSION = 0x00000001

# Compiler Flags ###############################################################

# Defines
COMMON_CFLAGS += -DLOG_TAG=\"[EndpointEchoTestInitiator]\"

# Makefile Includes ############################################################

include $(CHRE_PREFIX)/build/nanoapp/app.mk
