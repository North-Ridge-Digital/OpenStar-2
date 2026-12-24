"""i2 DataViewDescriptor record builder.

The i2 does not store the records the products ask for; it builds them on
demand from the DAL (Data\\DAL\\<Type>, one SQLite database per feed record
type) through the declarative definitions in Managed\\DataViewDescriptors\\
<Type>.xml. Each descriptor lists

  <Key>      key parts, taken from the product's resolved config key
             ("{PrimaryLocation}-{DayPlusZero}-FcstIconMapping-WxManMapping"
             -> LocKey, DayPart1, FcstMapping, WxManMapping)
  <Var>      a named value read from a DAL record by path
  <CondVar>  a named value chosen by the first matching case
  <Field>    an output field, read by path (with an optional default)
  <PyField>  an output field computed by a script in DataViewDescriptors\\Py
  <ConstField> an output field whose value is the literal text (with
             placeholders resolved)

Paths address DAL records as "<Type>:<key>/step[predicate]/.../@attr/text()",
where <key> and any {Placeholder} in a step or predicate come from the scope
built so far. The output record carries every Field/PyField/ConstField in
document order, empty when a path resolves to nothing -- verified against the
records the controller actually sent (a saved presentation's LocalObs body has
exactly the descriptor's field list, in order).

This is a port of the subset the engine's data records use; it is not the
whole i2 DataView engine (no XSLT config variants, no counter records).
"""
import argparse
import base64
import datetime
import os
import re
import sqlite3
import struct
import time
import zlib
import xml.etree.ElementTree as ET


class Dal:
    """Managed\\..\\Data\\DAL\\<Type> SQLite stores. Read-only."""

    def __init__(self, base):
        self.base = base
        self._conn = {}
        self._cache = {}

    def _connection(self, rtype):
        if rtype not in self._conn:
            path = os.path.join(self.base, rtype)
            if not os.path.exists(path):
                self._conn[rtype] = None
            else:
                self._conn[rtype] = sqlite3.connect("file:///" + path.replace("\\", "/") + "?mode=ro", uri=True)
        return self._conn[rtype]

    def raw(self, rtype, key):
        """The record body as XML text, or None."""
        if (rtype, key) in self._cache:
            return self._cache[(rtype, key)]
        con = self._connection(rtype)
        body = None
        if con is not None:
            row = con.execute("select xml from datarecords where key=?", (key,)).fetchone()
            if row and row[0] is not None:
                body = decode(row[0])
        self._cache[(rtype, key)] = body
        return body

    def element(self, rtype, key):
        body = self.raw(rtype, key)
        if body is None:
            return None
        try:
            return ET.fromstring(body)
        except ET.ParseError:
            return None

    def keys(self, rtype, pattern, limit=100):
        con = self._connection(rtype)
        if con is None:
            return []
        return [r[0] for r in con.execute("select key from datarecords where key like ? limit ?", (pattern, limit))]


def decode(text):
    """DAL 'xml' column: base64 of (4-byte little-endian length + raw deflate),
    or base64 of plain XML when the record is stored uncompressed."""
    raw = base64.b64decode(text)
    if raw[:1] == b"<":
        return raw.decode("utf-8", "replace")
    try:
        return zlib.decompress(raw[4:], -15).decode("utf-8", "replace")
    except zlib.error:
        return raw.decode("utf-8", "replace")


# ---------------------------------------------------------------------------
# path evaluation
RECORD_TYPES = {"LFRecord", "CurrentObservations", "DailyForecast", "HourlyForecast", "Mapping",
                "ClimatologyRecord", "DerivedMORecord", "DerivedDFRecord", "DerivedDDRecord",
                "DerivedAlmanacRecord", "ImageSequenceRecord", "DerivedHTRecord", "DHRecord",
                "Headline", "DerivedStaticRecord", "OCMRecord", "TIRecord", "TropicalAdvisory",
                "DerivedTravelRecord", "PollenObs", "PollenForecast", "AirQuality", "SkiConditions",
                "TidesForecast", "MarineHeadline", "DerivedBERecord", "DerivedActualsRecord",
                "DerivedDaypartCompositeFcstVocalClips", "DerivedObsVocalClips", "DerivedDFRecord"}
PLACEHOLDER = re.compile(r"\{(\w*)\}")


def resolve_placeholders(text, scope):
    return PLACEHOLDER.sub(lambda m: str(scope.get(m.group(1), scope.get(m.group(0), ""))), text)


def split_steps(path):
    """Split on '/' outside brackets; '//' marks a descendant step."""
    steps, buf, depth, i, descendant = [], "", 0, 0, False
    while i < len(path):
        c = path[i]
        if c == "[":
            depth += 1
        elif c == "]":
            depth -= 1
        if c == "/" and depth == 0:
            if buf:
                steps.append((descendant, buf))
                buf, descendant = "", False
            if i + 1 < len(path) and path[i + 1] == "/":
                descendant = True
                i += 1
        else:
            buf += c
        i += 1
    if buf:
        steps.append((descendant, buf))
    return steps


def parse_step(step):
    """'name[pred][pred]' -> (name, [predicates])"""
    name, preds = step, []
    while True:
        m = re.search(r"\[([^\]]*)\]\s*$", name)
        if not m:
            break
        preds.insert(0, m.group(1).strip())
        name = name[:m.start()]
    return name, preds


def match_predicate(node, pred, scope):
    pred = resolve_placeholders(pred, scope)
    parts = re.split(r"\s+and\s+", pred)
    if len(parts) > 1:
        return all(match_predicate(node, p, scope) for p in parts)
    parts = re.split(r"\s+or\s+", pred)
    if len(parts) > 1:
        return any(match_predicate(node, p, scope) for p in parts)
    m = re.fullmatch(r"\.\s*=\s*'([^']*)'", pred)
    if m:
        return (node.text or "") == m.group(1)
    m = re.fullmatch(r"\.\s*!=\s*'([^']*)'", pred)
    if m:
        return (node.text or "") != m.group(1)
    m = re.fullmatch(r"text\(\)\s*=\s*'([^']*)'", pred)
    if m:
        return (node.text or "") == m.group(1)
    m = re.fullmatch(r"@?([\w:-]+)\s*=\s*[\"']([^\"']*)[\"']", pred)
    if m:
        return node_value(node, m.group(1)) == m.group(2)
    m = re.fullmatch(r"@?([\w:-]+)\s*!=\s*[\"']([^\"']*)[\"']", pred)
    if m:
        return node_value(node, m.group(1)) != m.group(2)
    m = re.fullmatch(r"@?([\w:-]+)\s*=\s*substring\('([^']*)'\s*,\s*(\d+)\s*,\s*(\d+)\)", pred)
    if m:
        text = m.group(2)
        start, length = int(m.group(3)) - 1, int(m.group(4))
        return node_value(node, m.group(1)) == text[start:start + length]
    m = re.fullmatch(r"starts-with\(([\w:-]+)\s*,\s*[\"']([^\"']*)[\"']\)", pred)
    if m:
        return (node_value(node, m.group(1)) or "").startswith(m.group(2))
    return False


def node_value(node, name):
    """XPath-ish leaf: an attribute when the name is one, else the child
    element's text (the feed records carry fcst_valid_local as an element)."""
    if node.get(name) is not None:
        return node.get(name)
    child = node.find(name)
    return (child.text or "").strip() if child is not None else None


def select_nodes(path, scope, dal):
    """Resolve a descriptor path to a list of elements (None for a non-record
    path, which resolves to a literal string instead)."""
    path = path.strip()
    m = re.match(r"^(\w+):(\{?\w+\}?)(/.*)?$", path, re.S)
    if not (m and m.group(1) in RECORD_TYPES):
        return None
    key = resolve_placeholders(m.group(2), scope)
    root = dal.element(m.group(1), key)
    if root is None:
        return []
    nodes = [root]
    rest = (m.group(3) or "").lstrip("/")
    for descendant, step in split_steps(rest):
        name, preds = parse_step(resolve_placeholders(step, scope))
        if name == "text()":
            return [n for n in nodes if isinstance(n, ET.Element) and n.text is not None]
        if name.startswith("@"):
            return [n for n in nodes if isinstance(n, ET.Element) and n.get(name[1:]) is not None]
        out = []
        for node in nodes:
            if not isinstance(node, ET.Element):
                continue
            if name == "*":
                candidates = list(node)
            else:
                candidates = [c for c in node if c.tag == name]
                if not candidates and descendant:
                    candidates = [c for c in node.iter() if c.tag == name]
            for candidate in candidates:
                if all(match_predicate(candidate, p, scope) for p in preds):
                    out.append(candidate)
        nodes = out
        if not nodes:
            return []
    return nodes


def evaluate_path(path, scope, dal, debug=False):
    """Resolve a descriptor path to a string ('' when nothing matches)."""
    nodes = select_nodes(path, scope, dal)
    if nodes is None:
        # a source we do not have (event:, or a bare placeholder): the i2 treats
        # a missing source as no value rather than echoing the path
        text = resolve_placeholders(path.strip(), scope)
        return "" if re.match(r"^\w+:", text) else text
    if not nodes:
        return ""
    first = nodes[0]
    if not isinstance(first, ET.Element):
        return ""
    if path.strip().endswith("/@" + path.strip().rsplit("/@", 1)[-1]):
        attribute = path.strip().rsplit("/@", 1)[-1]
        return (first.get(attribute) or "").strip()
    return (first.text or "").strip()


def evaluate_exists(path, scope, dal):
    """True when the path selects at least one node (the CondVar test)."""
    nodes = select_nodes(path, scope, dal)
    if nodes is None:
        return resolve_placeholders(path.strip(), scope) != ""
    return bool(nodes)


# ---------------------------------------------------------------------------
class Descriptor:
    def __init__(self, path):
        self.root = ET.parse(path).getroot()
        self.key_parts = [k.text.strip() for k in self.root.findall("Key/KeyPart")]

    def build(self, dal, key, script_dir, scope_extra=None):
        """Build the record for a resolved config key. Returns (type, xml_text, scope)."""
        scope = dict(scope_extra or {})
        parts = key.split("-")
        for i, part in enumerate(parts):
            scope[str(i)] = part          # positional parts, all of them: a key can
            scope["{%d}" % i] = part      # carry more parts than <Key> declares
        for i, part in enumerate(self.key_parts):
            scope[part] = parts[i] if i < len(parts) else ""

        out = ET.Element(self.root.tag.replace("DataViewDescriptor", "record"))
        # Values are resolved before fields are emitted: a descriptor may use a
        # variable above its definition (LocalDailyFcst's FcstDayTmValue precedes
        # the PyVar that computes FcstDayTm), so evaluate in passes until stable.
        value_nodes = [n for n in self.root
                       if n.tag in ("Var", "CondVar", "ConstField", "PyVar", "PyField", "Field")]
        for _ in range(len(value_nodes) + 1):
            before = dict(scope)
            for node in value_nodes:
                tag, name = node.tag, node.findtext("Name")
                if tag == "Var":
                    scope[name] = evaluate_path(node.findtext("Path") or "", scope, dal)
                elif tag == "CondVar":
                    value = None
                    for case in node.findall("Case"):
                        if evaluate_exists(case.findtext("Path") or "", scope, dal):
                            value = case.findtext("Result")
                            break
                    if value is None:
                        default = node.find("Default")
                        value = default.findtext("Result") if default is not None else ""
                    scope[name] = value or ""
                elif tag == "ConstField":
                    scope[name] = resolve_placeholders(node.findtext("Value") or "", scope)
                elif tag == "Field":
                    path = (node.findtext("Path") or "").strip()
                    if not path:
                        # an empty path means the field carries the resolved key
                        # itself (LocalTextLabel, LocalImage, the playlist scroller)
                        value = key
                    else:
                        value = evaluate_path(path, scope, dal)
                    if value == "" and node.get("default") is not None:
                        value = node.get("default")
                    scope[name] = value
                else:  # PyVar / PyField
                    scope[name] = run_pyfield(node, scope, script_dir, dal)
            if before == scope:
                break
        # emit every Field/PyField/ConstField in document order
        for node in self.root:
            if node.tag in ("Field", "PyField", "ConstField"):
                child = ET.SubElement(out, node.findtext("Name"))
                value = scope.get(node.findtext("Name"), "")
                if value != "":
                    child.text = value
        return out


class TimeShim:
    """The descriptor scripts run under IronPython, where time.strptime accepts
    the %z zone offset the feed timestamps carry ("2016-09-28T06:34:25-0500").
    CPython's time.strptime does not, so %z goes through datetime."""

    strftime = staticmethod(time.strftime)
    gmtime = staticmethod(time.gmtime)
    localtime = staticmethod(time.localtime)
    mktime = staticmethod(time.mktime)
    time = staticmethod(time.time)

    @staticmethod
    def strptime(text, fmt):
        if "%z" in fmt:
            m = re.search(r"[+-]\d{4}$", text or "")
            if m:
                trimmed = fmt.replace("-%z", "").replace("%z", "")
                try:
                    return datetime.datetime.strptime(text[:m.start()], trimmed).timetuple()
                except ValueError:
                    pass
            try:
                return datetime.datetime.strptime(text, fmt).timetuple()
            except ValueError:
                pass
        return time.strptime(text, fmt)


def run_pyfield(node, scope, script_dir, dal):
    """Execute the descriptor's script the way the i2's Python host does: the
    script gets `param` (its ScriptParams, placeholders resolved) plus time and
    datetime, and the named function's return value is the field. A PyVar/PyField
    may instead carry inline <Code> with a Result() function."""
    script = node.findtext("Script")
    func = (node.findtext("EvaluateFunctionName") or "").strip()
    params = {}
    for p in node.findall("ScriptParam"):
        params[p.findtext("Name")] = resolve_placeholders(p.findtext("Value") or "", scope)

    class Param:
        def __getattr__(self, item):
            return params.get(item)

    glob = {"time": TimeShim, "datetime": datetime, "param": Param(), "dal": dal, "xImageSequence": None,
            "Config": type("Config", (), {"ImageCutsRoot": ""})()}
    code = node.findtext("Code")
    if code is not None:
        func = "Result"
        source = resolve_placeholders(code, scope)
        script = "<inline>"
    elif script:
        path = os.path.join(script_dir, script)
        if not os.path.exists(path):
            return ""
        source = open(path, encoding="utf-8", errors="ignore").read()
    else:
        return ""
    try:
        exec(compile(source, script, "exec"), glob)
        fn = glob.get(func.rstrip("()"))
        if fn is None:
            return ""
        result = fn()
    except Exception:
        return ""
    return "" if result is None else str(result)


def build_record(dal_base, descriptor_dir, dtype, key, script_dir=None):
    descriptor = Descriptor(os.path.join(descriptor_dir, dtype + ".xml"))
    dal = Dal(dal_base)
    node = descriptor.build(dal, key, script_dir or os.path.join(descriptor_dir, "Py"))
    node.tag = dtype
    return ET.tostring(node, encoding="unicode")


if __name__ == "__main__":
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--dal", default=r"D:\Program Files\TWC\I2\Data\DAL")
    ap.add_argument("--descriptors", default=r"D:\Program Files\TWC\I2\Managed\DataViewDescriptors")
    ap.add_argument("--type", required=True)
    ap.add_argument("--key", required=True)
    ap.add_argument("--compact", action="store_true")
    args = ap.parse_args()
    xml = build_record(args.dal, args.descriptors, args.type, args.key)
    if args.compact:
        import xml.dom.minidom as md
        print(md.parseString(xml).toprettyxml(indent=" ")[:4000])
    else:
        print(xml)
