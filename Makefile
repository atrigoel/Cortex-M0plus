######################################
# target
######################################
TARGET = firmware

# Extra flags to configure or test
#parts of software
EXTRA_FLAGS = -DDEBUG_CLOCK

######################################
# toolchain
######################################
CROSS_TOOL_DIR=/opt/apps/arm-gnu-toolchain/bin/
PREFIX = $(CROSS_TOOL_DIR)arm-none-eabi-
CC  = $(PREFIX)gcc
CXX = $(PREFIX)g++
AS  = $(PREFIX)gcc -x assembler-with-cpp
CP  = $(PREFIX)objcopy
SZ  = $(PREFIX)size
GDB = $(PREFIX)gdb
PYOCD = pyocd

ifeq ($(USE_CPP),1)
LD = $(CXX)
else
LD = $(CC)
endif

######################################
# device / board selection
#   All microcontroller-specific settings live in device.mk. 
######################################
include device.mk

######################################
# build options
######################################
# Select build type, 0 = Release, 1 = Debug
DEBUG		?= 1
# Optimization level: -O0 -O1 -O2 -O3 -Os -Og
# Link-Time Optimization (1 = on, 0 = off)
ifeq ($(DEBUG),1)
	OPT		?= -Og
	LTO		?= 1
else	#Release build optimization
	OPT		?= -O2
	LTO		?= 1
endif

ifeq ($(CORE),cortex-m0)
else ifeq ($(CORE),cortex-m0plus)
else
	$(error Unsupported CORE='$(CORE)'.)
endif

CPU	= -mcpu=$(CORE)
FLOAT_ABI =	-mfloat-abi=soft
MCU = $(CPU) -mthumb $(FLOAT_ABI)

######################################
# Include paths
######################################
C_INCLUDES = \
  -Iinc \
  -Ilib/CMSIS/Core/inc \
  -Ilib/CMSIS/Devices/$(CMSIS_FAMILY)/inc \
  -Ilib/Devices/$(CMSIS_FAMILY)/inc

######################################
# sources
######################################
include src/sources.mk
C_SOURCES += $(STARTUP)

######################################
# compiler / assembler / linker flags
######################################
COMMON_FLAGS = $(MCU) $(OPT) -Wall -Wextra -Wshadow \
               -fdata-sections -ffunction-sections \
			   -D$(DEVICE_FAMILY)

ifeq ($(USE_STDPERILIB),1)
	COMMON_FLAGS +=  -DUSE_STDPERIPH_DRIVER 
endif 

ifeq ($(USE_HAL_DRIVER),1)
	COMMON_FLAGS +=  -DUSE_HAL_DRIVER 
endif

ifeq ($(DEBUG),1)
COMMON_FLAGS += -g3 -gdwarf-2
endif
ifeq ($(LTO),1)
COMMON_FLAGS += -flto
endif

CFLAGS   = $(COMMON_FLAGS) $(C_INCLUDES) $(EXTRA_FLAGS) -std=c11 -MMD -MP 
######################################
# -nostartfiles : prevents gcc from generating startup files
######################################
LDFLAGS = $(MCU) -T$(LDSCRIPT) \
          -Wl,-Map=$(BUILD_DIR)/$(TARGET).map,--cref -Wl,--gc-sections -nostartfiles

######################################
# build directories / object lists
######################################
BUILD_DIR = build

OBJECTS  = $(addprefix $(BUILD_DIR)/,$(notdir $(C_SOURCES:.c=.o)))
vpath %.c $(sort $(dir $(C_SOURCES)))

######################################
# host OS helpers (Windows cmd vs POSIX shell)
######################################
ifeq ($(OS),Windows_NT)
MKDIR = cmd /c if not exist "$(subst /,\,$@)" mkdir "$(subst /,\,$@)"
RMDIR = cmd /c if exist "$(subst /,\,$(BUILD_DIR))" rmdir /S /Q "$(subst /,\,$(BUILD_DIR))"
else
MKDIR = mkdir -p $@
RMDIR = rm -rf $(BUILD_DIR)
endif

######################################
# build targets
######################################
.PHONY: all
all: $(BUILD_DIR)/$(TARGET).elf $(BUILD_DIR)/$(TARGET).hex $(BUILD_DIR)/$(TARGET).bin

$(BUILD_DIR)/%.o: %.c Makefile | $(BUILD_DIR)
	$(CC) -c $(CFLAGS) $< -o $@

$(BUILD_DIR)/$(TARGET).elf: $(OBJECTS) Makefile
	$(LD) $(OBJECTS) $(LDFLAGS) $(LIBS) -o $@
	$(SZ)  $@
	@echo ""
	@echo "***********************"
	@echo "Detailed Size Breakdown"
	@echo "***********************"
	$(SZ) -A $@

$(BUILD_DIR)/%.hex: $(BUILD_DIR)/%.elf | $(BUILD_DIR)
	$(CP) -O ihex $< $@

$(BUILD_DIR)/%.bin: $(BUILD_DIR)/%.elf | $(BUILD_DIR)
	$(CP) -O binary -S $< $@

$(BUILD_DIR):
	$(MKDIR)

######################################
# housekeeping
######################################
.PHONY: size
size: $(BUILD_DIR)/$(TARGET).elf
	$(SZ) $<
	@echo ""
	@echo "***********************"
	@echo "Detailed Size Breakdown"
	@echo "***********************"
	$(SZ) -A $<

.PHONY: flash
flash: $(BUILD_DIR)/$(TARGET).elf
	$(PYOCD) flash -t $(PYOCD_TARGET) $(if $(PYOCD_UNIQUE_ID),-u $(PYOCD_UNIQUE_ID)) -e sector $<

.PHONY: clean
clean:
	$(RMDIR)

.PHONY: 
config:
	@echo "DEVICE       = $(DEVICE)"
	@echo "TARGET       = $(TARGET)"
	@echo "CORE         = $(CORE)"
	@echo "MCU flags    = $(MCU)"
	@echo "FLOAT_ABI    = $(FLOAT_ABI)"
	@echo "OPT          = $(OPT)"
	@echo "DEBUG        = $(DEBUG)"
	@echo "LTO          = $(LTO)"
	@echo "USE_CPP      = $(USE_CPP)"
	@echo "CMSIS_DEVICE = $(CMSIS_DEVICE)"
	@echo "CMSIS_FAMILY = $(CMSIS_FAMILY)"
	@echo "STARTUP      = $(STARTUP)"
	@echo "LDSCRIPT     = $(LDSCRIPT)"
	@echo "PYOCD_TARGET = $(PYOCD_TARGET)"

# Include auto-generated header dependencies
-include $(wildcard $(BUILD_DIR)/*.d)
