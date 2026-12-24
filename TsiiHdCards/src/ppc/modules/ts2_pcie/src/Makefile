# ts2_pcie.ko - kbuild file (out of tree: make -C $(KDIR) M=$(PWD)).
# Object order = order of the four compilation units in the original .text
# (ts2_driver.c 0x0, hmc_io.c 0x4090, imc_io.c 0x47bc, msgq_io.c 0x4a38).
obj-m := ts2_pcie.o
ts2_pcie-objs := ts2_driver.o hmc_io.o imc_io.o msgq_io.o

EXTRA_CFLAGS += -I$(src)/../inc -I$(src)/../../../twccommon/inc -I$(src)/../../../../common/messages
EXTRA_CFLAGS += $(TS2_COMPAT_CFLAGS)
