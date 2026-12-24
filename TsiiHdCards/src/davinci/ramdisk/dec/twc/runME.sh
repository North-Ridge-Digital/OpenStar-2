#! /bin/sh


cd /twc
export DAVINCI_ID=`cat /proc/cmdline | cut -c6`
/sbin/insmod cmemk.ko phys_start=0x87800000 phys_end=0x8ba00000
/sbin/insmod dsplinkk.ko
/sbin/insmod ts2_davinci.ko
/twc/mapdmaq-hd
/bin/rm -f /dev/dsplink
/bin/mknod /dev/dsplink c 230 0
/bin/mknod /dev/twc_pci c 249 0
/bin/sleep 1
/sbin/ifup lo
/twc/TWCSerialServer &
/twc/TWCDecode &
exit 0


