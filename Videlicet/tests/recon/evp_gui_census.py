"""Byte census of a plugin directory (read only): which .evp files export PLUGIN_GUI_STATUS and which import the GUI state callbacks.

usage: python -I evp_gui_census.py <plugin dir> <out.tsv>
Columns: file, exports PLUGIN_GUI_STATUS, imports evSendGuiStatus, imports evSendGuiParameterShow, imports evHideParameter, exports PLUGIN_CHANGED_CALLBACK.
"""
import os
import sys

plugin_dir, out = sys.argv[1], sys.argv[2]
needles = [b"PLUGIN_GUI_STATUS", b"evSendGuiStatus", b"evSendGuiParameterShow", b"evHideParameter", b"PLUGIN_CHANGED_CALLBACK"]
rows = []
for name in sorted(os.listdir(plugin_dir), key=str.upper):
    if not name.lower().endswith(".evp"):
        continue
    with open(os.path.join(plugin_dir, name), "rb") as f:
        data = f.read()
    rows.append([name] + ["1" if n in data else "0" for n in needles])
with open(out, "w", encoding="utf-8", newline="\n") as f:
    f.write("file\tgui_status\tsend_status\tsend_show\thide\tchanged\n")
    for r in rows:
        f.write("\t".join(r) + "\n")
counts = [sum(int(r[i]) for r in rows) for i in range(1, 6)]
print("%d files; PLUGIN_GUI_STATUS %d, evSendGuiStatus %d, evSendGuiParameterShow %d, evHideParameter %d, CHANGED %d; status-or-show %d; gui_status and (status or show) %d" % (
    len(rows), *counts, sum(1 for r in rows if r[2] == "1" or r[3] == "1"), sum(1 for r in rows if r[1] == "1" and (r[2] == "1" or r[3] == "1"))))
