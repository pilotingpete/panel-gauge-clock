# All header locations for the compiler to search go here.
INCLUDE_DIR := \
Libraries/XMCLib/inc \
Libraries/CMSIS/Include \
Libraries/CMSIS/Infineon/XMC1300_series/Include \
Feat/inc \
App/inc \

INCLUDE_PATHS = $(addprefix -I $(PROJECT_LOC)/, $(INCLUDE_DIR))
