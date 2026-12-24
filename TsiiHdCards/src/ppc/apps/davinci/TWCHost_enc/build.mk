# Encoder TWCDM6467Server: TWCDM6467Server.c + TWCHostDM6467.c (C++, the same object as
# TWCEncServer's) + the encoder common library. Directory name INFERRED (no DWARF).
include davinci/common_enc/common_enc.mk

ENC_DM_OBJ := $(O)/encobjxx/davinci/TWCHost_enc/TWCDM6467Server.o
$(ENC_DM_OBJ): davinci/TWCHost_enc/TWCHostDM6467.h davinci/TWCHost_enc/TWCDaVinciStartup.h

$(O)/davinci/enc/TWCDM6467Server: $(ENC_DM_OBJ) $(ENC_HOST_OBJ) $(ENC_COMMON_OBJS)
	@mkdir -p $(dir $@)
	$(CXX) $(LDFLAGS) $^ -o $@ -lrt -lpthread

# only once every library source exists (keeps `make all` working while it is written)
ifeq ($(ENC_COMMON_COMPLETE),1)
DAVINCI_PROGS += $(O)/davinci/enc/TWCDM6467Server
endif
