"""Build the DAL snapshot the I2LibsCompare harness runs against.

Reads the unit's SQLite data stores (I:\\Program Files (x86)\\TWC\\i2\\Data\\DAL, opened read-only
and immutable, never written) and writes a copy to <out> (default
G:\\OS2-stage\\TWC.I2Libs-tests\\dal-snapshot):

  * every store up to --max-mb (default 200 MB) is copied whole;
  * larger stores (only AdDecisionRecord, 2.7 GB, on this unit) keep the first --sample rows by key;
  * every copy gets `expiration = NULL`, so SqliteStore.Get (which filters `expiration > now`)
    returns the 2015-2024 records at any wall-clock time. This is the only change to the data.

usage: python -I stage_dal.py [--src DIR] [--out DIR] [--max-mb N] [--sample N] [--only A,B]
"""
import argparse, os, shutil, sqlite3, sys

ap = argparse.ArgumentParser()
ap.add_argument("--src", default=r"I:\Program Files (x86)\TWC\i2\Data\DAL")
ap.add_argument("--out", default=r"G:\OS2-stage\TWC.I2Libs-tests-745\dal-snapshot")
ap.add_argument("--max-mb", type=int, default=200)
ap.add_argument("--sample", type=int, default=5000)
ap.add_argument("--only", default=None)
a = ap.parse_args()
if os.path.abspath(a.out).upper().startswith(("E:", "F:", "I:", "K:")):
    sys.exit("refusing to write under the read-only unit drives")
os.makedirs(a.out, exist_ok=True)
SCHEMA = "CREATE TABLE datarecords (key varchar(50) primary key not null, compressed bool not null, expiration datetime, xml text not null)"
only = set(a.only.split(",")) if a.only else None
for name in sorted(os.listdir(a.src)):
    if only and name not in only:
        continue
    src = os.path.join(a.src, name)
    if not os.path.isfile(src):
        continue
    dst = os.path.join(a.out, name)
    if os.path.exists(dst):
        os.remove(dst)
    ro = sqlite3.connect("file:" + src.replace("\\", "/") + "?mode=ro&immutable=1", uri=True)
    n = ro.execute("select count(*) from datarecords").fetchone()[0]
    size = os.path.getsize(src)
    if n == 0 or size > a.max_mb * 1024 * 1024:
        out = sqlite3.connect(dst)
        out.execute(SCHEMA)
        rows = ro.execute("select key, compressed, expiration, xml from datarecords order by key limit ?", (a.sample,)).fetchall()
        out.executemany("insert into datarecords values (?,?,?,?)", rows)
        how = "sampled %d of %d" % (len(rows), n)
    else:
        ro.close()
        shutil.copyfile(src, dst)
        out = sqlite3.connect(dst)
        how = "copied %d" % n
    try:
        out.execute("update datarecords set expiration = NULL")
        out.commit()
        out.close()
    except sqlite3.DatabaseError as e:
        # the unit's copy is damaged (e.g. DrySkin: "database disk image is malformed"):
        # keep whatever rows still read back, in key order
        out.close()
        os.remove(dst)
        out = sqlite3.connect(dst)
        out.execute(SCHEMA)
        ro = sqlite3.connect("file:" + src.replace("\\", "/") + "?mode=ro&immutable=1", uri=True)
        kept = 0
        try:
            for row in ro.execute("select key, compressed, NULL, xml from datarecords"):
                out.execute("insert or replace into datarecords values (?,?,?,?)", row)
                kept += 1
        except sqlite3.DatabaseError:
            pass
        out.commit()
        out.close()
        how = "DAMAGED on the unit (%s): kept %d readable rows" % (e, kept)
    print("%-40s %s" % (name, how), flush=True)
