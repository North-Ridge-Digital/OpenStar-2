# TWCSerialServer: one source, two builds.
#   decoder  -O0 like the original (its DWARF/line table: every local on the stack, atoi and
#            htons called through the PLT)
#   encoder  -O2 -DTWC_ENC_BUILD (default ring address 0x84000000, prints baseAddr+baseOffset)
# glibc 2.6 of the originals: 32-bit off_t (mmap, not mmap64) and time_t (struct timeval of
# select); Debian's cross gcc predefines _FILE_OFFSET_BITS=64 and _TIME_BITS=64.
# Original DT_NEEDED: dec librt libpthread libutil libstdc++ libm libgcc_s libc (ELDK default set),
# enc libpthread librt libutil libc; only libutil (openpty) is used.
TSS_DIR := davinci/TWCSerialServer
TSS_DEC_OBJ := $(O)/obj/$(TSS_DIR)/TWCSerialServer.o
TSS_ENC_OBJ := $(O)/obj/$(TSS_DIR)/TWCSerialServer_enc.o

$(TSS_DEC_OBJ) $(TSS_ENC_OBJ): CPPFLAGS += -U_FILE_OFFSET_BITS -U_TIME_BITS
$(TSS_DEC_OBJ): CFLAGS = -O0 -g
$(TSS_DEC_OBJ) $(TSS_ENC_OBJ): davinci/include/pcidrv.h davinci/include/TWCDaVinciStartup.h

$(TSS_ENC_OBJ): $(TSS_DIR)/TWCSerialServer.c
	@mkdir -p $(dir $@)
	$(CC) $(ALL_CFLAGS) $(CPPFLAGS) -DTWC_ENC_BUILD -c $< -o $@

$(O)/davinci/dec/TWCSerialServer: $(TSS_DEC_OBJ)
	@mkdir -p $(dir $@)
	$(CC) $(LDFLAGS) $^ -o $@ -lutil

$(O)/davinci/enc/TWCSerialServer: $(TSS_ENC_OBJ)
	@mkdir -p $(dir $@)
	$(CC) $(LDFLAGS) $^ -o $@ -lutil

DAVINCI_PROGS += $(O)/davinci/dec/TWCSerialServer $(O)/davinci/enc/TWCSerialServer
