# saBootApp (identical on both cards). gcc -O2 like the original; 32-bit off_t/time_t of
# glibc 2.6 (mmap, fseek/ftell, not the *64 variants). Original DT_NEEDED: the ELDK default
# set (librt libstdc++ libm libgcc_s libpthread libc); nothing beyond libc is used.
$(O)/obj/davinci/saBootApp/saBootApp.o: CPPFLAGS += -U_FILE_OFFSET_BITS -U_TIME_BITS
$(O)/obj/davinci/saBootApp/saBootApp.o: davinci/include/pcidrv.h

$(O)/davinci/saBootApp: $(O)/obj/davinci/saBootApp/saBootApp.o
	@mkdir -p $(dir $@)
	$(CC) $(LDFLAGS) $^ -o $@

DAVINCI_PROGS += $(O)/davinci/saBootApp
