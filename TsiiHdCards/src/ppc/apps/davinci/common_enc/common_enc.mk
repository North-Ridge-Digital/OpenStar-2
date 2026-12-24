# Encoder revision of the TWC common library and the encoder build rules, shared by
# TWCEncServer/build.mk and TWCHost_enc/build.mk (included by both, read once).
#
# Objects go below $(O)/encobj (C) and $(O)/encobjxx (C++) so that the davinci.mk
# pattern-specific CPPFLAGS (-Idavinci/common, the decoder revision) never apply to them.
# 32-bit off_t/time_t like glibc 2.6 of the originals (Debian's cross gcc predefines
# _FILE_OFFSET_BITS=64 and _TIME_BITS=64).
ifndef ENC_COMMON_MK
ENC_COMMON_MK := 1

ENC_INC := -Idavinci/include -Idavinci/common_enc -D_GNU_SOURCE -U_FILE_OFFSET_BITS -U_TIME_BITS

$(O)/encobj/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(ALL_CFLAGS) $(ENC_INC) -c $< -o $@

# .c sources the original compiled as C++ (mangled names in the symtab)
$(O)/encobjxx/%.o: %.c
	@mkdir -p $(dir $@)
	$(CXX) -x c++ $(ALL_CXXFLAGS) $(ENC_INC) -c $< -o $@

# link order of the originals' .text (symtab of TWCEncServer / encoder TWCDM6467Server)
ENC_COMMON_SRCS := TWCFifo TWCMemAllocator TWCMemory TWCMutex TWCStdIo TWCTime TWCTrace \
                   TWCFifoMaster TWCStdIoMaster TWCCond TWCSem
ENC_COMMON_OBJS := $(patsubst %,$(O)/encobj/davinci/common_enc/%.o,$(ENC_COMMON_SRCS))
ENC_COMMON_COMPLETE := $(if $(filter-out $(wildcard davinci/common_enc/*.c),$(patsubst %,davinci/common_enc/%.c,$(ENC_COMMON_SRCS))),0,1)
ENC_HOST_OBJ    := $(O)/encobjxx/davinci/TWCHost_enc/TWCHostDM6467.o

$(ENC_COMMON_OBJS) $(ENC_HOST_OBJ): $(wildcard davinci/common_enc/*.h)
$(ENC_HOST_OBJ): davinci/TWCHost_enc/TWCHostDM6467.h davinci/TWCHost_enc/TWCDaVinciStartup.h

endif
