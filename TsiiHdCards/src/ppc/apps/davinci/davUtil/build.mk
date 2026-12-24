# davUtil (identical on both cards). gcc -O2 like the original; 32-bit off_t of glibc 2.6
# (mmap, not mmap64). Original DT_NEEDED: libpthread libc; nothing beyond libc is used.
$(O)/obj/davinci/davUtil/davUtil.o: CPPFLAGS += -U_FILE_OFFSET_BITS -U_TIME_BITS
$(O)/obj/davinci/davUtil/davUtil.o: davinci/include/pcidrv.h

$(O)/davinci/davUtil: $(O)/obj/davinci/davUtil/davUtil.o
	@mkdir -p $(dir $@)
	$(CC) $(LDFLAGS) $^ -o $@

DAVINCI_PROGS += $(O)/davinci/davUtil
