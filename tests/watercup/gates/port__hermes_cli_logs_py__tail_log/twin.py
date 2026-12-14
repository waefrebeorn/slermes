"""twin for hermes_cli/logs.py:tail_log (thin: shared runtime, cross-OS)."""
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
    PY_MODULE = "hermes_cli/logs.py"
    PY_FN = "tail_log"
    C_FN = "cli_logs_tail"

    def call(self, inp, inputs, idx=0):
        # Temp HERMES_HOME with logs/agent.log from fixture;
        # capture stdout; normalize home path. Happy path only
        # (error arms sys.exit(1) -- unmeasured here).
        import io as _io
        import json as _json
        import os as _os
        import tempfile
        from contextlib import redirect_stdout
        from pathlib import Path as _P
        fx = _json.loads(inp)
        home = _P(tempfile.mkdtemp(prefix="wc_tail_"))
        ldir = home / "logs"
        ldir.mkdir(parents=True, exist_ok=True)
        hx = fx.get("log_hex")
        if hx:
            (ldir / "agent.log").write_bytes(bytes.fromhex(hx))
        old_home = _os.environ.get("HERMES_HOME")
        old_shome = _os.environ.get("SLERMES_HOME")
        _os.environ["HERMES_HOME"] = str(home)
        _os.environ.pop("SLERMES_HOME", None)
        buf = _io.StringIO()
        try:
            with redirect_stdout(buf):
                self._fn("agent", num_lines=int(fx.get("num_lines") or 50),
                         level=fx.get("level") or None,
                         session=fx.get("session") or None,
                         since=fx.get("since") or None,
                         component=fx.get("component") or None)
        finally:
            if old_home is None:
                _os.environ.pop("HERMES_HOME", None)
            else:
                _os.environ["HERMES_HOME"] = old_home
            if old_shome is not None:
                _os.environ["SLERMES_HOME"] = old_shome
        out = buf.getvalue()
        # log_file_path() renders the path with the user home compacted to "~", so the
        # temp home appears as "~/AppData/Local/Temp/wc_tail_x/logs/agent.log" and a plain
        # replace(str(home)) never matched (the harness normalises to <HOME>).
        home_s = str(home)
        variants = {home_s, home_s.replace(_os.sep, "/")}
        try:
            uh = str(_P.home()).replace(_os.sep, "/")
            hs = home_s.replace(_os.sep, "/")
            if hs.startswith(uh):
                variants.add("~" + hs[len(uh):])
        except Exception:
            pass
        for v in sorted(variants, key=len, reverse=True):
            if v:
                out = out.replace(v, "<HOME>")
        return out

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
