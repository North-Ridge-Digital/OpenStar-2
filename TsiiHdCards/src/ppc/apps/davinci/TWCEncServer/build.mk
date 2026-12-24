# TWCEncServer (encoder card): TWCEncServer.c + TWCHost_enc/TWCHostDM6467.c (C++, like the
# original) + the encoder revision of the common library (C). gcc -O2 like the original.
# Original DT_NEEDED: the ELDK default set (librt libstdc++ libm libgcc_s libc libpthread).
include davinci/common_enc/common_enc.mk

ENC_SRV_OBJ := $(O)/encobjxx/davinci/TWCEncServer/TWCEncServer.o
$(ENC_SRV_OBJ): davinci/TWCHost_enc/TWCHostDM6467.h davinci/TWCHost_enc/TWCDaVinciStartup.h

$(O)/davinci/enc/TWCEncServer: $(ENC_SRV_OBJ) $(ENC_HOST_OBJ) $(ENC_COMMON_OBJS)
	@mkdir -p $(dir $@)
	$(CXX) $(LDFLAGS) $^ -o $@ -lrt -lpthread

# only once every library source exists (keeps `make all` working while it is written)
ifeq ($(ENC_COMMON_COMPLETE),1)
DAVINCI_PROGS += $(O)/davinci/enc/TWCEncServer
endif
