"""twin for tools/tts_tool.py:_build_audio_delivery_files (thin: shared runtime, cross-OS)."""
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
    PY_MODULE = "tools/tts_tool.py"
    PY_FN = "_build_audio_delivery_files"
    C_FN = "tts_build_audio_delivery_files"

    def call(self, inp, inputs, idx=0):
        # Materialize temp audio files per kind; render
        # exc:<Type> or "<count>|<combined>|<basenames>".
        import json as _json
        import sys as _sys
        import tempfile
        from pathlib import Path
        fx = _json.loads(inp)
        kind = fx.get("kind") or ""
        d = Path(tempfile.mkdtemp(prefix="wc_tts_"))
        paths = []
        if kind == "single":
            p = d / "chunk0.mp3"
            p.write_bytes(b"x" * 10)
            paths = [str(p)]
        elif kind == "oversize":
            p = d / "chunk0.mp3"
            p.write_bytes(b"x" * 2000)
            paths = [str(p)]
        mod = _sys.modules.get("speech.synthesis.delivery")
        profile = mod.AudioDeliveryProfile(platform="telegram", max_file_bytes=1000)
        out_path = str(d / "out.mp3")
        try:
            final, combined = self._fn(paths, out_path, profile)
        except Exception as exc:
            return "exc:%s" % type(exc).__name__
        names = ",".join(Path(p).name for p in final)
        return "%d|%s|%s" % (len(final), combined, names)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
