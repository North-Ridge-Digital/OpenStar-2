#!/bin/bash
# usage: emulate_registration_runs.sh <copy of the i2HD unit plugin folder> <output folder> (VIZ_PYLIB = the directory unicorn is installed in)
# the emulated registrations that go into the catalog (tests/recon/emulate_registration.py); every --data-ok address was checked for write xrefs (none, or only
# ___security_init_cookie) in IDA; C = copies of the i2HD unit's plugin folder
C=${1:?copy of the unit plugin folder}; O=${2:?output folder}; R=$C
em(){ python -I "$(dirname "$0")/emulate_registration.py" "$@" 2>&1 | tail -1; }
rm -f "$O"/*.json
em $O/2DPatch.json $C/2DPatch.evp 10001110 --data-ok 1000C004:4
em $O/AlphaMap.json $C/AlphaMap.evp 10002272 --stop-at 1000252B --data-ok 1004005C:4 --data-ok 10040108:4
em $O/MapLayers.json $C/MapLayers.evp 10005F70 --data-ok 1000F170:0x84 --data-ok 1000F1F4:12 --data-ok 1000F2F8:16
em $O/MapLayersControl.json $C/MapLayersControl.evp 10001000 --data-ok 10003060:0xAA
em $O/MapTiler.json $C/MapTiler.evp 10007E80 --replaces 10007E80,10003890 --data-ok 10012170:12 --data-ok 10012270:16
em $O/FocusOnMap.json $C/FocusOnMap.evp 100015A0 --replaces 100015A0,100024B0 --data-ok 1000E18C:4
em $O/NavFinder.json $C/NavFinder.evp 100015B0 --replaces 100015B0,10001D90,10002160 --data-ok 1000A178:4
em $O/TrioScroll.json $C/TrioScroll.evp 10008870 --replaces 10008870,100304E0 --data-ok 100648B8:4
em $O/TrioScrollElement.json $C/TrioScrollElement.evp 10001710 --model 100014C0=int_to_string
em $O/shapeview.json $C/shapeview.evp PLUGIN_INIT --replaces 10002E20
em $O/Autofollow.json $C/Autofollow.evp PLUGIN_INIT --replaces 100047B0 --prefix --data-ok 10008004:8
em $O/FeedActivate.json $C/FeedActivate.evp PLUGIN_INIT --replaces 10002380,10001BD0 --data-ok 10020004:4 --data-ok 1002042C:4
em $O/FeedHideinRange.json $C/FeedHideinRange.evp PLUGIN_INIT --replaces 10002300,10001D30 --data-ok 10020004:4 --data-ok 100204AC:4
em $O/FeedView.json $C/FeedView.evp PLUGIN_INIT --replaces 100025A0,10001FD0 --data-ok 10027004:4 --data-ok 100274E4:4
em $O/TextFXPlusPlus.json $C/TextFXPlusPlus.evp PLUGIN_INIT --replaces 10003B20,10001780 --data-ok 1000B060:8 --data-ok 1000B080:16
for t in "TextFxAlpha 10001710,10001140" "TextFxColor 10001710,10001140" "TextFxJitter 10001710,10001140" "TextFxJitterAlpha 10001710,10001140" "TextFxJitterColor 10001710,10001140" \
         "TextFxJitterScale 10001760,10001140" "TextFxRotate 10001710,10001140" "TextFxScale 10001710,10001140" "TextFxSlide 10001700,10001150" "TextFxWrite 10001160,10001730"; do
  set -- $t; em $O/$1.json $C/$1.evp PLUGIN_INIT --replaces $2 --data-ok 10006030:8 --data-ok 10006090:12
done
em $O/TextFxExplode.json $C/TextFxExplode.evp PLUGIN_INIT --replaces 10001730,10001160 --data-ok 10007030:8 --data-ok 10007090:12
em $O/imageClip.json $C/imageClip.evp PLUGIN_INIT --replaces 10003380 --data-ok 10013008:16
# SoftClip: preferred_cpu's maximum is GetSystemInfo's dwNumberOfProcessors (6136B905 / 612FAE65), recorded as {"sys": "cpus"}
em $O/SoftclipTexture.json $C/SoftclipTexture.evp PLUGIN_INIT --replaces 6136B7D0,61362930
em $O/SoftclipDrawPixels.json $C/SoftclipDrawPixels.evp PLUGIN_INIT --replaces 612FAD30,612F24D0
# boost::lexical_cast<std::string>(int) at 10002B30 names value_<n> / action_<n>; 1002E784 is the security cookie (only ___security_init_cookie writes it)
em $O/ControlActiontable.json $C/ControlActiontable.evp PLUGIN_INIT --model 10002B30=int_to_string --data-ok 1002E784:4
# qtrender's statically linked sprintf 100056B0 (vsnprintf 10005660, size -1) names rep_fld_<n> / rep_cnt_<n>; the name and radio string tables have no writers
em $O/qtrender.json $C/qtrender.evp PLUGIN_INIT --model 100056B0=sprintf --data-ok 10021014:4 --data-ok 10021338:0x18 --data-ok 10021370:0x10 --data-ok 10021394:0x10
