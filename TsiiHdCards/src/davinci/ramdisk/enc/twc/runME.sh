#! /bin/sh


cd /twc
#####/sbin/insmod cmemk.ko phys_start=0x87000000 phys_end=0x8b000000
#####/sbin/insmod cmemk.ko phys_start=0x86000000 phys_end=0x8b000000
#/sbin/insmod cmemk.ko phys_start=0x84000000 phys_end=0x8b000000
/sbin/insmod cmemk.ko phys_start=0x84000000 phys_end=0x8e000000
/sbin/insmod dsplinkk.ko
/sbin/insmod ts2_davinci.ko

# /twc/mapdmaq-hd # What exactly does this do anyway???
/bin/rm -f /dev/dsplink
/bin/mknod /dev/dsplink c 230 0
/bin/mknod /dev/twc_pci c 249 0
/bin/sleep 1
/sbin/ifup lo
/twc/TWCSerialServer &
./runEnc.sh &
exit 0


