"""twin for hermes_cli/banner.py:load_banner_snapshot (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase
_SPECS = [('buf', None, 'char')]
_LENY = __import__('re').compile(
    '(count|len|num|size|length|total|^n$)')


def _outvals(result):
    n = len(_SPECS)
    if isinstance(result, tuple):
        if len(result) == n:
            return list(result)
        if len(result) == n + 1:
            return list(result[1:])
        raise ValueError('arity:' + str(len(result)))
    if n == 1:
        kind, ct, name = _SPECS[0]
        if kind == 'buf':
            return [result]
        if (isinstance(result, (str, bytes, list, dict, set,
                tuple)) and _LENY.search(name or '')):
            return [len(result)]
        return [result]
    raise ValueError('arity:non-tuple')


def _enc_out(sp, v):
    kind, ct, name = sp
    if kind == 'buf':
        if isinstance(v, bytes):
            return v.decode('utf-8', 'replace')
        return v if isinstance(v, str) else str(v)
    if ct == 'bool':
        return 'true' if v else 'false'
    if ct in ('double', 'float'):
        return '%.17g' % float(v)
    return str(int(v))

def _strtol(s):
    m = __import__('re').match('[+-]?[0-9]+', str(s))
    return int(m.group()) if m else 0


def _strtod(s):
    m = __import__('re').match(
        '[+-]?([0-9]+([.][0-9]*)?|[.][0-9]+)([eE][+-]?[0-9]+)?',
        str(s))
    return float(m.group()) if m else 0.0


def _cvt(p, v):
    a = str(p.annotation) if p.annotation is not p.empty else ''
    al = a.lower()
    if 'path' in al:
        from pathlib import Path
        return Path(v) if isinstance(v, str) else v
    if 'bytes' in al and 'str' not in al:
        return (v.encode('utf-8', 'surrogateescape')
                if isinstance(v, str) else v)
    if 'bool' in al and 'str' not in al:
        # A fixture bool arrives as a real bool (JSON true/false), and
        # str(True) == "True" does not match _strtol's number pattern, so this
        # returned 0: EVERY boolean parameter was False. The C side was told
        # "True" and the twin answered False, and for gates where the C also
        # mis-read the text both sides agreed on "false" -- agreement for the
        # wrong reason, which no cup can detect.
        if isinstance(v, bool):
            return v
        _t = str(v).strip().lower()
        if _t in ('true', 'false'):
            return _t == 'true'
        return _strtol(v) != 0
    if ('int' in al and 'point' not in al and 'print' not in al
            and 'interface' not in al):
        return _strtol(v)
    if 'float' in al or 'double' in al:
        return _strtod(v)
    if ('dict' in al or 'list' in al or 'map' in al or 'seq' in al
            or 'tuple' in al or 'set' in al or 'json' in al):
        try:
            import json as _j
            return _j.loads(v)
        except Exception:
            return None
    return v


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/banner.py"
    PY_FN = "load_banner_snapshot"
    C_FN = "banner_load_snapshot"

    def call(self, inp, inputs, idx=0):
        # Materialize temp home per kind; for match/badshape
        # compute the fingerprint with the module's own
        # banner_snapshot_fingerprint over the same home files.
        # Render "null" or "blob|<tools count>".
        import json as _json
        import os as _os
        import sys as _sys
        import tempfile
        fx = _json.loads(inp)
        kind = fx.get("kind") or ""
        home = tempfile.mkdtemp(prefix="wc_snap_")
        cache = _os.path.join(home, "cache")
        _os.makedirs(cache, exist_ok=True)
        old_home = _os.environ.get("HERMES_HOME")
        old_shome = _os.environ.get("SLERMES_HOME")
        _os.environ["HERMES_HOME"] = home
        _os.environ.pop("SLERMES_HOME", None)
        snap = _os.path.join(cache, "banner_snapshot.json")
        mod = _sys.modules.get("hermes_cli.banner")
        try:
            if kind == "invalid":
                with open(snap, "w", encoding="utf-8") as fh:
                    fh.write("not json")
            elif kind == "wrongfp":
                blob = {"fingerprint": "deadbeef", "enabled_toolsets": [],
                        "tools": [], "toolset_map": {}, "availability": {},
                        "skills_by_category": {}}
                with open(snap, "w", encoding="utf-8") as fh:
                    _json.dump(blob, fh)
            elif kind in ("match", "badshape"):
                with open(_os.path.join(home, "config.yaml"), "w", encoding="utf-8") as fh:
                    fh.write("model: x\n")
                with open(_os.path.join(home, ".env"), "w", encoding="utf-8") as fh:
                    fh.write("A=1\n")
                fp = mod.banner_snapshot_fingerprint()
                blob = {"fingerprint": fp, "enabled_toolsets": [],
                        "toolset_map": {}, "availability": {},
                        "skills_by_category": {}}
                if kind == "match":
                    blob["tools"] = [{"function": {"name": "ping"}}]
                with open(snap, "w", encoding="utf-8") as fh:
                    _json.dump(blob, fh)
            r = self._fn(None)
        finally:
            if old_home is None:
                _os.environ.pop("HERMES_HOME", None)
            else:
                _os.environ["HERMES_HOME"] = old_home
            if old_shome is not None:
                _os.environ["SLERMES_HOME"] = old_shome
        if r is None:
            return "null"
        return "blob|%d" % len(r.get("tools") or [])

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
