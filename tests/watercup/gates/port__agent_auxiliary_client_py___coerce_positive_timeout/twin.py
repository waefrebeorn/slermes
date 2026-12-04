"""twin for agent/auxiliary_client.py:_coerce_positive_timeout (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase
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


def _num(s):
    """The fixture is text; the function takes a number. '30' -> 30, '2.5' -> 2.5, '1e3' -> 1000.0,
    and anything non-numeric stays a string so the rejection path is exercised too."""
    t = (s or "").strip()
    try:
        v = float(t)
    except ValueError:
        return t
    if v.is_integer() and "." not in t and "e" not in t.lower():
        return int(v)
    return v

class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "_coerce_positive_timeout"
    C_FN = "_coerce_positive_timeout"

    def call(self, inp, inputs, idx=0):
        return self._fn(_num(inp))

    def norm(self, c, result):
        import inspect as _ic
        if _ic.iscoroutine(result):
            import asyncio as _aio
            result = _aio.run(result)
        c.valstr("%.17g" % float(result))


_t = _Twin()
trace = _t.trace
run = _t.run
