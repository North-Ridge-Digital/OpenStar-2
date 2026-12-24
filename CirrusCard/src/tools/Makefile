# Cirrus (i2Jr) card utility programs - /twc/*.arm except dispatcher.arm.
#
# Build from WSL:   sh src/tools/build.sh        (copies this directory to native /tmp and runs make)
# Output:           out/tools/<name>.arm         (out/ is gitignored)
# The 32-bit i686 toolchain cannot stat files on /mnt/g (drvfs 64-bit inode numbers ->
# EOVERFLOW "Value too large for defined data type"), so neither the compiler nor the sources
# nor the libraries may live on /mnt/g; build.sh stages everything under /tmp.
#
# Toolchain: CodeSourcery Sourcery G++ Lite 2009q1-203 (gcc 4.3.3, glibc 2.8), the compiler
# named in every original's .comment section ("GCC: (Sourcery G++ Lite 2009q1-203) 4.3.3").
#
# Flags and why:
#   * g++ for every tool: 9 tools are certainly C++ (iostream, std::map, istringstream,
#     classes); all 23 have libstdc++.so.6 in DT_NEEDED, i.e. they were linked by g++ with
#     the same command line. .ARM.exidx is NOT evidence by itself: the 2009q1 specs add
#     -funwind-tables to every C and C++ compile. For the tools that use only C library
#     calls (queue_dump, debug_read, tone, ...) C and C++ compilation give the same code,
#     so the binaries cannot tell; they are .cpp for uniformity (and rebuild byte-size exact).
#   * -O2: matches the originals' code shape - std::endl/operator<< inlined (widen/put/flush
#     sequences in main), static helpers called once inlined (audiotest set_hwparams/
#     set_swparams/help), push {r4-..,lr} prologues without frame pointer, constant-folded
#     static "max_phase". -O1 does not inline those, -O3/-Os change the call structure.
#   * -lrt -lpthread -lasound: the originals' DT_NEEDED is identical for all 24 programs:
#     librt, libpthread, libasound, libstdc++, libm, libgcc_s, libc (g++ adds the last four).
#     So one generic link line was used for everything.
#   * libasound comes from the card's own rootfs (read-only: G:\i2cards\extracted\cirrus\lib,
#     alsa-lib 1.0.24.1) so the versioned symbols (ALSA_0.9 / ALSA_0.9.0rc4) match; the
#     2009q1 sysroot has no ALSA. ALSA headers: alsa-lib 1.2.14 (copied from WSL
#     libasound2-dev to G:\OS2-stage\cirrus\alsa-include). The prototypes of the functions used
#     are unchanged between the two versions; SND_PCM_FORMAT_LAST differs and audiotest pins
#     the 1.0.x value (43).
#   * No -g and no strip: the rebuilds keep their symbol tables so the IDA export
#     can name functions for verify_elf.py.

TC       ?= $(HOME)/arm-2009q1
CROSS    ?= $(TC)/bin/arm-none-linux-gnueabi-
CXX      := $(CROSS)g++
# ASOUND_DIR: directory holding the card's libasound.so (staged from the rootfs by build.sh)
ASOUND_DIR ?= asound
ALSA_INC ?= alsa-include
OUT      ?= ../../out/tools

CXXFLAGS ?= -O2 -Wall
CPPFLAGS += -I.
LDFLAGS  += -L$(ASOUND_DIR)
LDLIBS   := -lrt -lpthread -lasound

SIMPLE := bypass contclos_test debug_read debug_write ethernet_loopback i2c_read i2c_write \
          led_display mac_read mac_write pcie_dump pcie_mode pcie_reg pcie_slow pcr_test \
          prcm_config_app pwm_test queue_dump saColorBarEnable tone audiotest
TOOLS  := $(SIMPLE) pcie_test test_composite

all: $(addprefix $(OUT)/,$(addsuffix .arm,$(TOOLS)))

$(OUT):
	mkdir -p $@

$(OUT)/audiotest.arm: CPPFLAGS += -I$(ALSA_INC)

$(addprefix $(OUT)/,$(addsuffix .arm,$(SIMPLE))): $(OUT)/%.arm: %.cpp | $(OUT)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -o $@ $< $(LDFLAGS) $(LDLIBS)

# PcieMsgQ.cpp is a separate translation unit in the original (assert file "PcieMsgQ.cpp").
$(OUT)/pcie_test.arm: pcie_test.cpp PcieMsgQ.cpp PcieMsgQ.h | $(OUT)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -o $@ pcie_test.cpp PcieMsgQ.cpp $(LDFLAGS) $(LDLIBS)

# test_composite: test/test_composite.cpp + composite_thread.cpp + twc_thread.cpp
TC_SRC := $(wildcard test_composite/*.cpp)
$(OUT)/test_composite.arm: $(TC_SRC) $(wildcard test_composite/*.h) | $(OUT)
	$(CXX) $(CPPFLAGS) -Itest_composite $(CXXFLAGS) -o $@ $(TC_SRC) $(LDFLAGS) $(LDLIBS)

clean:
	rm -f $(addprefix $(OUT)/,$(addsuffix .arm,$(TOOLS)))

.PHONY: all clean
