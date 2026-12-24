#! /bin/sh

ID=`cat /proc/cmdline | cut -c 6`
if [ $ID = 0 ] ; then
        cd /twc
        ./TWCEncode_gpp -D TWCEncode
        sleep 5;
fi

if [ $ID = 1 ] ; then
        cd /twc
        ./TWCAudEnc_gpp -D TWCAudEnc
        sleep 5;
fi

if [ $ID = 2 ] ; then
        cd /twc
        ./TWCPreproc_gpp -D TWCPreproc
        sleep 5;
fi

if [ $ID = 3 ] ; then
        cd /twc
        ./TWCPreproc_gpp -D TWCPreproc
        sleep 5;
fi




