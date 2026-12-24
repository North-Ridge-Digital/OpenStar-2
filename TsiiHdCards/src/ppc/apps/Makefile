# PowerPC user-space programs of the TSTORM2 / MISTRAL cards other than tsii.x:
# /twc/davinci/{TWCDM6467Server,TWCEncServer,TWCSerialServer,saBootApp,davUtil} and
# /twc/utils/*. Built with the Debian cross gcc 14 (tools/toolchain/env.sh) against its
# glibc 2.41 sysroot; the originals were built with ELDK 4.2 (gcc 4.2.2, glibc 2.6).
#
#   source tools/toolchain/env.sh; make -C src/ppc/apps [O=<outdir>] [all|davinci|utils]
#
# Flags:
#   -fno-pie -no-pie       the originals are ET_EXEC at 0x10000000
#   -mlong-double-64       ELDK's glibc 2.6 had 64-bit long double: the originals import
#                          __nldbl_printf & co.; glibc 2.41 headers redirect the same way
#   -fno-inline-*, -fno-optimize-sibling-calls
#                          keep one function per original function so that
#                          tools/exec_callcmp.py can compare call lists
#   -fcommon               gcc 4.2 put tentative definitions in COMMON
#   -g                     DWARF for tools/exec_structcmp.py (struct layouts vs original)
CROSS   ?= powerpc-linux-gnu-
T       ?= $(HOME)/os2-stage/toolchain
SYSROOT ?= $(T)/root
O       ?= $(HOME)/os2-stage/hdcards/apps
CC      := $(CROSS)gcc --sysroot=$(SYSROOT)
CXX     := $(CROSS)g++ --sysroot=$(SYSROOT)

COMPAT  := -fno-pie -mlong-double-64 -fcommon -fno-stack-protector -U_FORTIFY_SOURCE \
           -fno-inline-small-functions -fno-inline-functions-called-once \
           -fno-optimize-sibling-calls -fno-ipa-icf -fno-ipa-sra -fno-ipa-cp \
           -fno-partial-inlining -fno-tree-loop-distribute-patterns
WARN    := -Wall -Wno-unused-but-set-variable -Wno-unused-variable -Wno-format-truncation \
           -Wno-stringop-truncation -Wno-address-of-packed-member -Wno-unused-result
CFLAGS  ?= -O2 -g
ALL_CFLAGS   = $(CFLAGS) $(COMPAT) $(WARN) -std=gnu99
ALL_CXXFLAGS = $(CFLAGS) $(COMPAT) $(WARN) -fno-exceptions -fno-rtti
LDFLAGS ?= -no-pie

.PHONY: all davinci utils clean
all: davinci utils

include davinci/davinci.mk
include utils/utils.mk

# C sources; the .mk files add include paths with target-specific CPPFLAGS
$(O)/obj/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(ALL_CFLAGS) $(CPPFLAGS) -c $< -o $@

# .c sources the original compiled as C++ (DWARF producer "GNU C++")
$(O)/objxx/%.o: %.c
	@mkdir -p $(dir $@)
	$(CXX) -x c++ $(ALL_CXXFLAGS) $(CPPFLAGS) -c $< -o $@

clean:
	rm -rf $(O)
