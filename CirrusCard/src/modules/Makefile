# Out-of-tree build of the Cirrus (i2Jr) card modules against a configured
# Linux 2.6.37 TI814x PSP tree. See docs/BUILD-kernel.md.
#
#   make KDIR=~/cirrus-kernel CROSS_COMPILE=/path/arm-2009q1/bin/arm-none-linux-gnueabi- OUT=../../out/modules
#
# Each module directory has its own Kbuild (twc_dma.ko is built from dma.c, as the
# original's STT_FILE symbol says). KBUILD_EXTRA_SYMBOLS points modpost at the
# card kernel's exported-symbol CRCs (Module.symvers generated from i2jr.zImage).

KDIR          ?= $(HOME)/cirrus-kernel
CROSS_COMPILE ?= arm-none-linux-gnueabi-
OUT           ?= $(CURDIR)/../../out/modules
MODULES       := twc_dma pwm pwm_dev timer

all: $(MODULES)

$(MODULES):
	$(MAKE) -C $(KDIR) ARCH=arm CROSS_COMPILE=$(CROSS_COMPILE) M=$(CURDIR)/$@ modules
	mkdir -p $(OUT)
	cp $(CURDIR)/$@/$@.ko $(OUT)/

clean:
	for m in $(MODULES); do $(MAKE) -C $(KDIR) ARCH=arm M=$(CURDIR)/$$m clean; done

.PHONY: all clean $(MODULES)
