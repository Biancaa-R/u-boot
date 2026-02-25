# board/<vendor>/secure_iot/config.mk

# Remove PIC/PIE flags inherited from the generic RISC-V config
PLATFORM_CPPFLAGS := $(filter-out -fPIC -fPIE, $(PLATFORM_CPPFLAGS))

# If you also need to remove them from relocation flags
PLATFORM_RELFLAGS := $(filter-out -fPIC -fPIE, $(PLATFORM_RELFLAGS))

# Add any board-specific flags if needed
PLATFORM_CPPFLAGS += -fno-pic
