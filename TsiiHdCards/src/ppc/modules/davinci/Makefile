# ts2_davinci.ko (PPC side) - kbuild file (out of tree: make -C $(KDIR) M=$(PWD)).
# One compilation unit, ppc/modules/davinci/pcidrv.c.
obj-m := ts2_davinci.o
ts2_davinci-objs := pcidrv.o

EXTRA_CFLAGS += -I$(src)/../../twccommon/inc
EXTRA_CFLAGS += $(TS2_COMPAT_CFLAGS)
