# /twc/davinci programs. Each program directory may add a build.mk of its own.
#
# common/   the TWC common library (I2HD/decoder/common) in the revision linked into the
#           decoder TWCDM6467Server (DWARF-exact types)
# TWCHost/  decoder TWCDM6467Server: TWCDM6467Server.c + TWCHostDM6467.c, compiled as C++
#           like the original (DWARF producer "GNU C++ 4.2.2"); the library is C
DAVINCI_INC := -Idavinci/include -Idavinci/common -D_GNU_SOURCE

$(O)/obj/davinci/%.o:   CPPFLAGS += $(DAVINCI_INC)
$(O)/objxx/davinci/%.o: CPPFLAGS += $(DAVINCI_INC)

# link order of the original's .text (DWARF compile units of the decoder TWCDM6467Server)
COMMON_SRCS := TWCTrace TWCFifo TWCMemory TWCMutex TWCCond TWCMemAllocator TWCSem TWCTime \
               TWCStdIo TWCStdIoMaster TWCFifoMaster
COMMON_OBJS := $(patsubst %,$(O)/obj/davinci/common/%.o,$(COMMON_SRCS))

DEC_DM_OBJS := $(O)/objxx/davinci/TWCHost/TWCDM6467Server.o $(O)/objxx/davinci/TWCHost/TWCHostDM6467.o \
               $(COMMON_OBJS)
# original DT_NEEDED: librt libstdc++ libm libgcc_s libc libpthread
$(O)/davinci/dec/TWCDM6467Server: $(DEC_DM_OBJS)
	@mkdir -p $(dir $@)
	$(CXX) $(LDFLAGS) $^ -o $@ -lrt -lpthread

DAVINCI_PROGS := $(O)/davinci/dec/TWCDM6467Server

-include $(wildcard davinci/*/build.mk)

davinci: $(DAVINCI_PROGS)
