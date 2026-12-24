# ts2_davinci.ko for the DM6467 ARM: MontaVista 2.6.10_mvl401-davinci_evm-PSP_01_30_00_082,
# arm_v5t_le-gcc 3.4.3 (MontaVista 3.4.3-25.0.104.0600975).  KDIR = the PSP 1.30.00.082 kernel tree.
obj-m := ts2_davinci.o
ts2_davinci-objs := pcidrv.o
KDIR ?= /opt/mv_pro_4.0.1/montavista/pro/devkit/lsp/ti-davinci/linux-2.6.10_mvl401
all:
	$(MAKE) -C $(KDIR) M=$(CURDIR) ARCH=arm CROSS_COMPILE=arm_v5t_le- modules
clean:
	$(MAKE) -C $(KDIR) M=$(CURDIR) clean
