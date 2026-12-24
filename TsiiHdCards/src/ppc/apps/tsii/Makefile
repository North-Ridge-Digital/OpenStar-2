# tsii.x - the TSTORM2/MISTRAL card daemon (/twc/tsii.x), reconstructed.
#
#   source tools/toolchain/env.sh
#   make -C src/ppc/apps/tsii [O=<outdir>] [BOOST=<boost_1_38_0 dir>] [CARDLIB=<card /lib>]
#
# The original was built by ELDK 4.2 (gcc 4.2.2, glibc 2.6) WITHOUT optimisation for the
# C++ part (frame-pointer prologues, every inline/template out of line) and with -O2 for
# the TWC C library and the fpga/Nielsen helpers. We build with the Debian cross gcc 14:
#   -O0 -std=gnu++98                 the C++ units, as the original
#   -D_GLIBCXX_USE_CXX11_ABI=0       COW std::string: same libstdc++ imports (_ZNSs...) as 4.2
#   -mlong-double-64                 glibc 2.6 had 64-bit long double (__nldbl_printf & co.)
#   -fno-pie -no-pie -fcommon        ET_EXEC at 0x10000000, tentative definitions in COMMON
# Boost 1.38 headers (BOOST) and the card's own libboost_thread-gcc42-mt-1_38.so.1.38.0
# (CARDLIB, linked against, never modified) give the same boost.thread imports.
CROSS   ?= powerpc-linux-gnu-
T       ?= $(HOME)/os2-stage/toolchain
SYSROOT ?= $(T)/root
O       ?= $(HOME)/os2-stage/hdcards/tsii
BOOST   ?= /mnt/g/OS2-stage/toolchain/src/boost_1_38_0
CARDLIB ?= /mnt/g/i2cards/extracted/decoder/lib
TWC     ?= ../davinci
CXX     := $(CROSS)g++ --sysroot=$(SYSROOT)
CC      := $(CROSS)gcc --sysroot=$(SYSROOT)

COMPAT   := -pthread -fno-pie -mlong-double-64 -fcommon -fno-stack-protector -U_FORTIFY_SOURCE \
            -U_TIME_BITS -U_FILE_OFFSET_BITS
WARN     := -Wall -Wno-unused-variable -Wno-unused-but-set-variable -Wno-deprecated-declarations \
            -Wno-unused-local-typedefs -Wno-placement-new
# _GLIBCXX__PTHREADS: boost 1.38's config/stdlib/libstdcpp3.hpp turns threads on only when
# libstdc++ defines it (gcc 3.4-4.x did; gcc 14 defines _GLIBCXX_HAS_GTHREADS instead)
CPPFLAGS := -I. -I../../../common/messages -I$(TWC)/TWCHost -I$(TWC)/common -I$(TWC)/include \
            -isystem $(BOOST) -D_GLIBCXX_USE_CXX11_ABI=0 -D_GLIBCXX__PTHREADS
CXXFLAGS ?= -O0 -g -std=gnu++98 -include compat/boost138_glibc.h
OPTFLAGS ?= -O2 -g -std=gnu++98 -include compat/boost138_glibc.h \
            -fno-inline-small-functions -fno-inline-functions-called-once
LDFLAGS  ?= -pthread -no-pie
LIBS     := $(CARDLIB)/libboost_thread-gcc42-mt-1_38.so.1.38.0 -lrt -lpthread -lm

# C++ units compiled -O0 like the original (tsii.x 0x10007214..0x10032388)
SRCS_O0 := main.cpp FrameBuffer.cpp MsgDispatcher.cpp Msg.cpp MsgChannel.cpp \
           OfflineDecoderMgr.cpp OnlineDecoderMgr.cpp PipelineMgr.cpp TestCbObject.cpp \
           FrameFree.cpp BrdConfigMgr.cpp NielsenMgr.cpp
# optimised C++ helpers (0x1003f824..0x10040840)
SRCS_OPT := NielsenCommander.cpp FpgaAccess.cpp
SRCS     := $(wildcard $(SRCS_O0) $(SRCS_OPT))
OBJS     := $(patsubst %.cpp,$(O)/obj/%.o,$(SRCS))

# The TWC C library linked into tsii.x (0x10032388..0x1003f824, see twclib_map.h) is the
# one reconstructed in ../davinci (same unit order as the original link).
TWC_SRCS := TWCHost/TWCHostDM6467.c $(addprefix common/,TWCTrace.c TWCFifo.c TWCMemory.c \
            TWCMutex.c TWCCond.c TWCMemAllocator.c TWCSem.c TWCTime.c TWCStdIo.c \
            TWCStdIoMaster.c TWCFifoMaster.c)
TWCOBJS  := $(patsubst %.c,$(O)/obj/twc/%.o,$(TWC_SRCS))
TWCFLAGS := -O2 -g -std=gnu99 -D_GNU_SOURCE -I$(TWC)/include -I$(TWC)/common -I$(TWC)/TWCHost \
            -fno-inline-small-functions -fno-inline-functions-called-once -fno-optimize-sibling-calls

.PHONY: all objs clean
all: $(O)/tsii.x
objs: $(OBJS)

$(O)/obj/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(if $(filter $<,$(SRCS_OPT)),$(OPTFLAGS),$(CXXFLAGS)) $(COMPAT) $(WARN) $(CPPFLAGS) -c $< -o $@

$(O)/obj/twc/%.o: $(TWC)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(TWCFLAGS) $(COMPAT) -w -c $< -o $@

$(O)/tsii.x: $(OBJS) $(TWCOBJS)
	$(CXX) $(LDFLAGS) -o $@ $^ $(LIBS)

clean:
	rm -rf $(O)
