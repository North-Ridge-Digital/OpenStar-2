"""Inventory of the engine commands the database scripts of a unit send (A6a, docs/ARTIST_DATABASES.md).

usage: python -I pool_script_inventory.py <main directory of a scratch copy of the unit's scripts> <out.tsv>

For every `write` / `write_and_wait` call (also `$objects(communication) write ...` split over lines) of the scripts
pool_manager, pool_dirlist, pool_editor, geom_edit, geom_reference_editor, geometry_editor, material_pool_edit, material_editor,
font_edit, image_edit, search_editor, object_table it writes one row: script, line, the command template
(`$var` and `[..]` replaced by <v>), the location kind and the verb. The status column is filled from STATUS below: a (kind, verb)
pair that this phase handles is `implemented`, one that is handled in part `partial`, the rest `missing`. The table is written by hand
from the engine's handlers (src/viz_engine.cpp pool_common / pool_object_verbs / material_pool / image_object / image_import /
tree_search, src/pool_store.cpp) and checked by the tests (tests/pool_store_tests.cpp); this script only extracts the call sites.
"""
import re
import sys
from pathlib import Path

SCRIPTS = ["pool_manager", "pool_dirlist", "pool_editor", "geom_edit", "geom_reference_editor", "geometry_editor", "material_pool_edit", "material_editor",
           "font_edit", "image_edit", "search_editor", "object_table"]

# (kind, verb) -> (status, note). kind: POOL (<POOL> or <POOL>*<folder or object>), OBJECT (<object>*<part>), EDITOR, MAIN, OTHER
STATUS = {
    ("POOL", "GET_GROUPS_DETAIL"): ("implemented", "Pool::Get_Groups_Detail 0060D0B0, A3"),
    ("POOL", "GET_DETAIL"): ("implemented", "keys are {} {} {} (the decompile prints them literally), dates %010ld"),
    ("POOL", "GET"): ("implemented", ""),
    ("POOL", "GET_GROUPS"): ("implemented", ""),
    ("POOL", "GET_ALL_GROUPS"): ("implemented", ""),
    ("POOL", "GET_GROUPS_DOWN"): ("implemented", ""),
    ("POOL", "FOLDER_EXIST"): ("implemented", "stat of the folder in the pool or the save root"),
    ("POOL", "EXIST"): ("implemented", ""),
    ("POOL", "ADD_GROUP"): ("implemented", "Pool::Add_Group 0060D8C0, into the save root"),
    ("POOL", "COPY_GROUP"): ("implemented", "Pool::Copy_group 0060EED0: the folder goes INTO the target folder; into the save root"),
    ("POOL", "MOVE_GROUP"): ("partial", "only folders of the save root, onto an existing folder; a pool folder and a rename to a new name are refused (the engine's _frename would lose the source)"),
    ("POOL", "DELETE"): ("partial", "objects and folders of the save root; pool files and folders are refused"),
    ("POOL", "FORCE_DELETE"): ("partial", "as DELETE"),
    ("POOL", "MOVE"): ("partial", "objects of the save root; a pool object is refused (a rename of a pool object is a MOVE)"),
    ("POOL", "COPY"): ("implemented", "Pool::Copy 0060E610 into the save root (.peak .icon .asset); `GEOM*<n> COPY` saves a container's geometry"),
    ("POOL", "KEY_SET"): ("implemented", "Pool::Asset_Set 0060F980 (.asset file and `assets` of the save root)"),
    ("POOL", "SEARCH_DETAIL"): ("implemented", "Pool::Asset_Search 00610AD0; the Asset view that sends it is not packed in the shipped script"),
    ("POOL", "NEW"): ("partial", "MATERIAL NEW and SCENE NEW; GEOM / FONT / IMAGE NEW are not reconstructed (no object to create)"),
    ("POOL", "SAVE_TO_DATABASE"): ("partial", "SCENE and MATERIAL objects; the other pools' objects are files that nothing edits"),
    ("POOL", "SAVE_AS"): ("partial", "SCENE, MATERIAL; GEOM / FONT / IMAGE copy the loaded file"),
    ("POOL", "SAVE"): ("partial", "SCENE, MATERIAL; nothing to write for an unchanged GEOM / FONT / IMAGE"),
    ("POOL", "LOAD"): ("implemented", "SCENE, MATERIAL (a Peak_Material), GEOM / FONT / IMAGE (the file exists)"),
    ("POOL", "CLOSE"): ("implemented", ""),
    ("POOL", "IS_CHANGED"): ("implemented", ""),
    ("POOL", "RELOAD"): ("implemented", ""),
    ("POOL", "IMPORT"): ("partial", "IMAGE: plain TIFF files below <save root>\\import; other formats, GeoTIFF, an RGB + alpha pair, GEOM / FONT / SCENE imports are explicit stops"),
    ("POOL", "SNAPSHOT"): ("missing", "needs the renderer's screen read-back (RENDERER_BASE::get_screen)"),
    ("POOL", "COMBINE"): ("missing", "PICTURE::Combine is not reconstructed"),
    ("POOL", "EXPORT"): ("missing", "PICTURE::Export writes arbitrary directories and formats (ALIAS JPG PNG SGI TGA TIF); no encoder, and the target is outside the save root"),
    ("POOL", "GET_BUILT_IN"): ("implemented", "A3 (IMAGE, GEOM, FUNCTION, SHADER)"),
    ("POOL", "GET_BUILT_IN_GROUPS"): ("implemented", "A4b"),
    ("MAIN", "IS_IMPORTABLE"): ("partial", "files and directories below <save root>\\import, images only (is_importable_picture 004E13D0); the other pools' importers are not reconstructed"),
    ("OBJECT", "NAME GET"): ("partial", "IMAGE (loaded pool image); MATERIAL via the A2 handlers; GEOM / FONT pool objects not reconstructed"),
    ("OBJECT", "SIZE GET"): ("implemented", "IMAGE"),
    ("OBJECT", "TYPE GET"): ("partial", "IMAGE: ALPHA / RGB / RGBA; GEOM: the REFERENCE editor's container case (A4a)"),
    ("OBJECT", "VIDEO_SOURCE GET"): ("implemented", "IMAGE"),
    ("OBJECT", "VIDEOSIZE GET"): ("implemented", "IMAGE"),
    ("OBJECT", "DATA GET"): ("implemented", "MATERIAL (A2 handler)"),
    ("OBJECT", "COLOR GET"): ("implemented", "MATERIAL"),
    ("OBJECT", "COLOR SET"): ("implemented", "MATERIAL"),
    ("OBJECT", "SHININESS SET"): ("implemented", "MATERIAL"),
    ("OBJECT", "ALPHA SET"): ("implemented", "MATERIAL"),
    ("OBJECT", "DIFFUSE SET"): ("implemented", "MATERIAL"),
    ("OBJECT", "AMBIENT SET"): ("implemented", "MATERIAL"),
    ("OBJECT", "EMISSION SET"): ("implemented", "MATERIAL"),
    ("OBJECT", "SPECULAR SET"): ("implemented", "MATERIAL"),
    ("OBJECT", "SIZE SET"): ("missing", "PICTURE::Scale"),
    ("OBJECT", "CROP SET"): ("missing", "PICTURE::Crop"),
    ("OBJECT", "FLIP SET"): ("missing", "PICTURE::Flip"),
    ("OBJECT", "BLUR SET"): ("missing", "PICTURE::Blur"),
    ("OBJECT", "INVERT SET"): ("missing", "PICTURE::Invert"),
    ("OBJECT", "TYPE SET"): ("missing", "PICTURE_DATA::Convert_to_format"),
    ("OBJECT", "GET_BITMAPS"): ("missing", "Fontpool::bitmap_all_characters 00480560 draws every glyph with OpenGL"),
    ("OBJECT", "POOL_LOCATION GET"): ("partial", "container geometry (A4a)"),
    ("OBJECT", "SHADING GET"): ("partial", "container geometry (A2)"),
    ("OBJECT", "SHADING*ANGLE GET"): ("partial", "container geometry (A2)"),
    ("OBJECT", "LOD*DATA GET"): ("partial", "container geometry (A2)"),
    ("EDITOR", "CREATE"): ("partial", "SCENE and MATERIAL editors; GEOM / FONT / IMAGE pool objects: explicit stop (OpenGL windows)"),
    ("EDITOR", "WINDOW_OPEN_ON_PARENT"): ("partial", "SCENE editors; the others follow EDITOR CREATE"),
    ("EDITOR", "SET_OBJECT"): ("partial", "SCENE and MATERIAL editors (A3b, A4a)"),
    ("EDITOR", "WINDOW_RESIZE"): ("partial", "SCENE and MATERIAL editors"),
    ("EDITOR", "GRAB_SAVE"): ("missing", "IMAGE_EDITOR grab of the video input"),
    ("MAIN", "@KEY GET"): ("implemented", "A3: CLicense::command 006B0620 (every feature answers licensed)"),
    ("TREE", "SEARCH"): ("implemented", "SCENETREE::command 0065BE50, A6a"),
    ("TREE", "SEARCH_RESET"): ("implemented", ""),
    ("TREE", "GET_SEARCH_RESULT"): ("implemented", ""),
    ("TREE", "SEARCH_SELECT_ALL"): ("implemented", ""),
    ("TREE", "SEARCH_PROPERTY"): ("missing", "SCENETREE::search_for_container_property_loop 0065A620 (2,256 bytes) is not reconstructed"),
    ("STAGE", "SEARCH_KEYFRAME"): ("implemented", "A5"),
}

CALL = re.compile(r'(?:\$objects\(communication\)|communication)\s+(write_and_wait|write)\s+"((?:[^"\\]|\\.)*)"', re.S)


def normalise(text):
    text = re.sub(r"\\\n\s*", " ", text)
    text = re.sub(r"\[[^\[\]]*\]", "<v>", text)
    text = re.sub(r"\$\{?[A-Za-z_][\w:()]*\}?", "<v>", text)
    text = re.sub(r"\s+", " ", text).strip()
    return text


def classify(template):
    words = template.split(" ")
    location = words[0]
    verb = words[1] if len(words) > 1 else ""
    parts = location.split("*")
    if location.startswith("@KEY"):
        return "MAIN", "@KEY " + verb
    if location.startswith("MAIN"):
        return "MAIN", verb
    if location.startswith("EDITOR") or location.startswith("<v>") and verb in ("WINDOW_OPEN_ON_PARENT", "WINDOW_RESIZE", "SET_OBJECT", "GRAB_SAVE") or template.startswith("EDITOR"):
        return "EDITOR", verb
    if "TREE" in parts and verb.startswith("SEARCH") or verb == "GET_SEARCH_RESULT" and "TREE" in parts:
        return "TREE", verb
    if "ANIMATION" in parts and verb in ("SEARCH_KEYFRAME", "GET_SEARCH_RESULT"):
        return "STAGE", "SEARCH_KEYFRAME"
    if len(parts) >= 2 and parts[0] == "<v>" and parts[-1].isupper() and verb in ("GET", "SET", "ACTIVATE", "DEACTIVATE", "REBUILD", "ALIGN", "FLIP", "INVOKE"):
        part = parts[-1] if len(parts) == 2 else "*".join(parts[1:])
        return "OBJECT", f"{part} {verb}"
    if len(parts) >= 2 and parts[0] in ("<v>",) and verb in ("GET_BITMAPS",):
        return "OBJECT", verb
    return "POOL", verb


def main():
    main_dir, out = Path(sys.argv[1]), Path(sys.argv[2])
    rows = []
    for script in SCRIPTS:
        path = main_dir / f"{script}.itk"
        if not path.exists():
            continue
        text = path.read_text(encoding="latin-1")
        for m in CALL.finditer(text):
            line = text.count("\n", 0, m.start()) + 1
            template = normalise(m.group(2))
            kind, verb = classify(template)
            status, note = STATUS.get((kind, verb), ("missing", "no handler: answered with an explicit not reconstructed / unknown command error") if kind != "OBJECT" else ("missing", "no handler"))
            rows.append((script, line, m.group(1), template, kind, verb, status, note))
    with out.open("w", encoding="utf-8", newline="\n") as fh:
        fh.write("script\tline\tsend\ttemplate\tkind\tverb\tstatus\tnote\n")
        for r in rows:
            fh.write("\t".join(str(x) for x in r) + "\n")
    counts = {}
    for r in rows:
        counts[r[6]] = counts.get(r[6], 0) + 1
    print(len(rows), "call sites", counts)


if __name__ == "__main__":
    main()
