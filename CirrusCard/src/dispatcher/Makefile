# dispatcher.arm -- rebuilt with the toolchain the original was built with:
# "GCC: (Sourcery G++ Lite 2009q1-203) 4.3.3" (.comment of every TWC binary), glibc 2.8.
# Run in WSL (trivalent) through tools/build_dispatcher.sh (the 2009q1 cc1plus is a 32-bit
# binary that cannot stat files on /mnt/g), or directly from a native directory:
#                          make            -> build/dispatcher.arm
#                          make check      -> compile layout_check.cpp (offset asserts)
#
# The original's NEEDED order (librt, libpthread, libasound, libstdc++, libm, libgcc_s,
# libc) gives the link line; its .text order (dispatcher, composite_thread, twc_thread,
# PcieMsgQ, pwm_control) the object order. No -mcpu: Tag_CPU_name "ARM10TDMI" is the
# toolchain default. Optimisation INFERRED (-O2), see VERIFY.md.
#
# ALSA: the card's /lib/libasound.so.2 (alsa-lib 1.0.24.1) is linked directly from the
# read-only rootfs; headers are alsa-lib 1.2.14's (G:\OS2-stage\cirrus\alsa-include), whose
# prototypes for the functions used here are unchanged.

TC      ?= /mnt/g/OS2-stage/cirrus/toolchain/arm-2009q1
CROSS   ?= $(TC)/bin/arm-none-linux-gnueabi-
ROOTFS  ?= /mnt/g/i2cards/extracted/cirrus
ALSAINC ?= /mnt/g/OS2-stage/cirrus/alsa-include
OUT     ?= build

CXX      = $(CROSS)g++
CXXFLAGS = -O2 -Wall -I../common/messages -I../modules/twc_dma -I$(ALSAINC)
LDLIBS   = -lrt -lpthread $(OUT)/libasound.so.2

OBJS = dispatcher.o composite_thread.o twc_thread.o PcieMsgQ.o pwm_control.o

all: $(OUT)/dispatcher.arm

$(OUT):
	mkdir -p $(OUT)

# link against a copy so the rootfs stays untouched (the linker only reads it)
LIBASOUND ?= $(ROOTFS)/lib/libasound.so.2.0.0
$(OUT)/libasound.so.2: $(LIBASOUND) | $(OUT)
	cp $< $@

$(OUT)/%.o: %.cpp *.h | $(OUT)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(OUT)/dispatcher.arm: $(addprefix $(OUT)/,$(OBJS)) $(OUT)/libasound.so.2
	$(CXX) -o $(OUT)/dispatcher.sym.arm $(addprefix $(OUT)/,$(OBJS)) $(LDLIBS)
	$(CROSS)strip -o $@ $(OUT)/dispatcher.sym.arm

check: | $(OUT)
	$(CXX) $(CXXFLAGS) -Wno-invalid-offsetof -fsyntax-only layout_check.cpp

clean:
	rm -rf $(OUT)

.PHONY: all check clean
