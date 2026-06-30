# board/<vendor>/secure_iot/config.mk
# /* SPDX-License-Identifier: GPL-2.0+ */
# /*
#  * Mindgrove Secure IoT Board Header
#  * Author : Biancaa Ramesh <biancaa2210329@ssn.edu.in>
#  */

# Remove PIC/PIE flags inherited from the generic RISC-V config
PLATFORM_CPPFLAGS := $(filter-out -fPIC -fPIE, $(PLATFORM_CPPFLAGS))

# If you also need to remove them from relocation flags
PLATFORM_RELFLAGS := $(filter-out -fPIC -fPIE, $(PLATFORM_RELFLAGS))

# Add any board-specific flags if needed
PLATFORM_CPPFLAGS += -fno-pic
