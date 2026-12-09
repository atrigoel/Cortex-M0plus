# =============================================================================
#  device.mk  --  SINGLE source of truth for the target microcontroller.
# =============================================================================


# ---- Pick the target part (must match a preset block below) -----------------
DEVICE ?= STM32G030F6P6


# ---- Per-device presets -----------------------------------------------------
# CORE         : Cortex-M core
# CMSIS_DEVICE : CMSIS device macro -> passed as -D<...>; selects the register header.
# CMSIS_FAMILY : CMSIS family folder: Libraries/CMSIS/Device/<PartIdentifier>/Include
# LDSCRIPT     : linker script (memory map) for this part.
# STARTUP      : startup / vector table for this part.
ifeq ($(shell printf '%s' "$(DEVICE)" | cut -c 1-7)XX,STM32G0XX)
	CORE			?= cortex-m0plus
	PYOCD_TARGET	?= $(shell printf '%s' "$(DEVICE)" | cut -c 1-12 | tr '[:upper:]' '[:lower:]')x
	CMSIS_FAMILY	?= $(shell printf '%s' "$(DEVICE)" | cut -c 1-7)xx
	DEVICE_FAMILY	?= $(shell printf '%s' "$(DEVICE)" | cut -c 1-9)xx
	LDSCRIPT		?= ldscripts/$(DEVICE).ld
	STARTUP			?= src/startup/startup_$(shell printf '%s' "$(DEVICE_FAMILY)" | tr '[:upper:]' '[:lower:]').c
else
	$(error Unknown DEVICE '$(DEVICE)'. Add a preset block for it in device.mk \
          (define CORE, CMSIS_DEVICE, CMSIS_FAMILY, LDSCRIPT, STARTUP))
endif

#uncomment to test variable values
#Testing variable values `make -f device.mk print-<VARIABLE>`
print-%:
	@echo '$* = $($*)'