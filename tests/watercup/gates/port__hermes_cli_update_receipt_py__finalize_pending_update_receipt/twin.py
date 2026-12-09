"""twin for hermes_cli/update_receipt.py:finalize_pending_update_receipt (thin: shared runtime, cross-OS)."""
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


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/update_receipt.py"
    PY_FN = "finalize_pending_update_receipt"
    C_FN = "finalize_pending_update_receipt"

    def call(self, inp, inputs, idx=0):
        # Temp home; begin a receipt, then finalize-pending
        # with the fixture exit_code (absent -> None). Render
        # "<outcome>|<exit_code|absent>" from the persisted
        # run file, or "null".
        import json as _json
        import os as _os
        import sys as _sys
        import tempfile
        from pathlib import Path
        fx = _json.loads(inp)
        code = fx.get("exit_code")
        home = tempfile.mkdtemp(prefix="wc_fin_")
        old_home = _os.environ.get("HERMES_HOME")
        old_shome = _os.environ.get("SLERMES_HOME")
        _os.environ["HERMES_HOME"] = home
        _os.environ.pop("SLERMES_HOME", None)
        mod = _sys.modules.get("hermes_cli.update_receipt")
        try:
            mod.begin_update_receipt()
            p = self._fn(code, "")
            if p is None:
                return "null"
            data = _json.loads(Path(p).read_text(encoding="utf-8"))
        finally:
            if old_home is None:
                _os.environ.pop("HERMES_HOME", None)
            else:
                _os.environ["HERMES_HOME"] = old_home
            if old_shome is not None:
                _os.environ["SLERMES_HOME"] = old_shome
        ec = data.get("exit_code", "absent")
        return "%s|%s" % (data.get("outcome", "?"), ec)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
