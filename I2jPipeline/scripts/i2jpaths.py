"""Location-independent paths for the I2jPipeline workflow scripts.

The repository root is derived from this file's location (scripts/..), so the
tree can live anywhere.  Override with the environment variable I2J_REPO.

Two builds of I2JPipeline.exe 6.14.1 are reconstructed here (docs/BUILDS.md):

  hd  "Built Oct 16 2015 12:00:20", 4,148,140 bytes  (IntelliStar 2 HD, XP)
  jr  "Built Oct 16 2015 12:00:59", 4,381,838 bytes  (IntelliStar 2 Jr, Win7)
  jr615  6.15.1 08/31/2018 "Built Feb 22 2019 16:05:13", 4,406,279 bytes
         (the Jr pipeline of the i2xD unit; docs/BUILDS.md)

Per-build locations:
  decomp_raw/<build>/   raw Hex-Rays exports (never edited)
  .ida/<build>/         DWARF harvest (cu_manifest.json, dwarf_types.json, ...)

The input binary is always an argument (``--binary``) or the environment
variable I2J_BINARY.  KNOWN_BINARIES only records where the evidence copies
were found (PROVENANCE.json) so that a missing argument produces a useful
message; scripts never write next to the binary.

IDA scripts: idat passes script arguments through idc.ARGV, e.g.
  idat -A -S"scripts/ida_export.py --build jr" <db.i64>
"""
import argparse
import os
import sys

SCRIPTS = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.environ.get("I2J_REPO") or os.path.dirname(SCRIPTS))

BUILDS = ("hd", "jr", "jr615")
DEFAULT_BUILD = os.environ.get("I2J_BUILD", "hd")

# Where the evidence copies were found (read-only).  Hints only.
KNOWN_BINARIES = {
    "hd": r"G:\i2cards\intellistar2hd\Program Files\TWC\I2JrPipeline\I2JPipeline.exe",
    "jr": r"E:\Program Files (x86)\TWC\I2JrPipeline\I2jPipeline.exe",
    "jr615": r"I:\Program Files (x86)\TWC\I2JrPipeline\I2jPipeline.exe",
}


def repo(*parts):
    return os.path.join(REPO, *parts)


def raw_dir(build=None):
    """decomp_raw/<build>: untouched Hex-Rays export of that build."""
    return repo("decomp_raw", build or DEFAULT_BUILD)


def meta_dir(build=None):
    """.ida/<build>: DWARF harvest + IDA stats of that build."""
    return repo(".ida", build or DEFAULT_BUILD)


def stage_dir(build=None):
    """Scratch/database directory (outside the repo).  I2J_STAGE overrides."""
    base = os.environ.get("I2J_STAGE") or os.path.join(
        os.path.splitdrive(REPO)[0] + os.sep, "OS2-stage", "ida")
    return os.path.join(base, "i2jpipeline-" + (build or DEFAULT_BUILD))


def binary_path(arg=None, build=None, required=True):
    p = arg or os.environ.get("I2J_BINARY")
    if p:
        return p
    hint = KNOWN_BINARIES.get(build or DEFAULT_BUILD)
    if hint and os.path.exists(hint):
        return hint
    if required:
        sys.exit("binary path required: pass --binary <I2JPipeline.exe> or set "
                 "I2J_BINARY (evidence copy for build %r: %s)" % (build or DEFAULT_BUILD, hint))
    return None


def ida_argv():
    """Script arguments under idat (idc.ARGV) or plain python (sys.argv)."""
    try:
        import idc  # noqa: F401
        return list(idc.ARGV[1:])
    except Exception:
        return sys.argv[1:]


def common_args(argv=None, description=None, binary=False):
    ap = argparse.ArgumentParser(description=description)
    ap.add_argument("--build", choices=BUILDS, default=DEFAULT_BUILD)
    if binary:
        ap.add_argument("--binary", help="path of I2JPipeline.exe (read-only)")
    ns, rest = ap.parse_known_args(argv if argv is not None else sys.argv[1:])
    return ns, rest
