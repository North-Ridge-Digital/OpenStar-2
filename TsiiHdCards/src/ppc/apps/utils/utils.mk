# /twc/utils programs (identical on TSTORM2 and MISTRAL): one source file each
# (the FPGA tools also #include fpga_mem.h).
# The originals all NEED the ELDK default set (librt libstdc++ libm libgcc_s libpthread
# libc); only what the code uses is linked here.
UTILS := set_boot_leds fpga_peek fpga_poke fpga_poke_loop davinci_speed ti_uart_loader ts_rec \
         adv7393 i2c_read i2c_write pll sdPll ts_test at45 ethUtil \
         nielMemTest nielCmdTest
UTIL_LIBS_default :=
UTIL_LIBS_nielCmdTest := -lstdc++ -lpthread

# glibc 2.6 of the originals: 32-bit off_t and time_t (open/mmap/lseek, not the *64
# variants, unless a program calls those explicitly). Debian's cross gcc predefines
# _FILE_OFFSET_BITS=64 and _TIME_BITS=64.
$(O)/obj/utils/%.o: CPPFLAGS += -U_FILE_OFFSET_BITS -U_TIME_BITS
# gcc 4.2 called strcmp/memcmp even with short constant strings; gcc 14 expands them
# inline. gcc 14 also merges the identical "bl printf; return -1" tails of the many
# error paths (crossjumping), which gcc 4.2 did not: keep them apart for exec_callcmp.
$(O)/obj/utils/%.o: CPPFLAGS += -fno-builtin-strcmp -fno-builtin-memcmp -fno-builtin-strncmp \
                               -fno-crossjumping
# The originals call putchar/getchar & co. out of line: no glibc extern inlines
# (bits/stdio.h would turn putchar into putc).
$(O)/obj/utils/%.o: CPPFLAGS += -D__NO_INLINE__
# gcc 14 unrolls small loops at -O2 on powerpc (gcc 4.2 never did).
$(O)/obj/utils/%.o: CPPFLAGS += -fno-unroll-loops
# ... and peels 2-iteration loops completely (loop header copying makes them
# straight-line code), which gcc 4.2 kept as loops (at45: -fno-tree-ch for one function).
$(O)/obj/utils/ti_uart_loader.o: CPPFLAGS += --param max-completely-peel-times=1 -fno-tree-ch
$(O)/obj/utils/at45.o: CPPFLAGS += --param max-completely-peel-times=1

# nielMemTest: gcc 4.2 kept strlen() of its local menu arrays; gcc 14 folds them.
$(O)/obj/utils/nielMemTest.o: CPPFLAGS += -fno-builtin-strlen
# nielMemTest's original is C++ with a .symtab (FpgaRegIo::Open/Close methods): compile
# it as C++ so that the names match (the other programs here are C, also those whose
# originals were C++ but are stripped).
$(O)/obj/utils/nielMemTest.o: utils/nielMemTest.c utils/fpga_mem.h
	@mkdir -p $(dir $@)
	$(CXX) -x c++ $(ALL_CXXFLAGS) $(CPPFLAGS) -c $< -o $@
# nielCmdTest: C++ too (std::string), with exceptions, C++98 and the pre-C++11
# copy-on-write std::string of gcc 4.2's libstdc++.
$(O)/obj/utils/nielCmdTest.o: CPPFLAGS += -fexceptions -std=gnu++98 -D_GLIBCXX_USE_CXX11_ABI=0
$(O)/obj/utils/nielCmdTest.o: utils/nielCmdTest.c utils/fpga_mem.h
	@mkdir -p $(dir $@)
	$(CXX) -x c++ $(ALL_CXXFLAGS) $(CPPFLAGS) -c $< -o $@

# sdPll was built without optimisation (frame pointer, spilled arguments everywhere)
$(O)/obj/utils/sdPll.o: CFLAGS := -O0 -g

utils: $(addprefix $(O)/utils/,$(UTILS))

$(addprefix $(O)/obj/utils/,$(addsuffix .o,fpga_peek fpga_poke fpga_poke_loop ti_uart_loader ts_rec ts_test)): utils/fpga_mem.h

$(O)/utils/%: $(O)/obj/utils/%.o
	@mkdir -p $(dir $@)
	$(CC) $(LDFLAGS) $< -o $@ $(or $(UTIL_LIBS_$*),$(UTIL_LIBS_default))
