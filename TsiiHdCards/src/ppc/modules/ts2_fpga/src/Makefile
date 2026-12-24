# ts2_fpga.ko - kbuild file (out of tree: make -C $(KDIR) M=$(PWD)).
# Object order = order of the four compilation units in the original .text
# (ts2fpga_driver.c 0x0, ts2fpga_ioctl.c 0x2a68, ts2fpga_mbox.c 0x3290, TwcVitc.c 0x40a4).
obj-m := ts2_fpga.o
ts2_fpga-objs := ts2fpga_driver.o ts2fpga_ioctl.o ts2fpga_mbox.o TwcVitc.o

EXTRA_CFLAGS += -I$(src)/../inc -I$(src)/../../../twccommon/inc -I$(src)/../../../../common/messages
EXTRA_CFLAGS += $(TS2_COMPAT_CFLAGS)
# gcc 14 moves the init/thread functions to .text.unlikely; gcc 4.2 kept one .text, where
# the calls between static functions need no relocation.
EXTRA_CFLAGS += -fno-reorder-functions

# The original build stamps differ per file ("17:12:56" in ts2fpga_driver.c, "17:12:57" in
# ts2fpga_mbox.c); TS2_COMPAT_CFLAGS fixes __TIME__ to 17:12:53 (ts2_pcie.ko).
CFLAGS_ts2fpga_driver.o += -U__TIME__ -D__TIME__=\"17:12:56\"
CFLAGS_ts2fpga_mbox.o += -U__TIME__ -D__TIME__=\"17:12:57\"
