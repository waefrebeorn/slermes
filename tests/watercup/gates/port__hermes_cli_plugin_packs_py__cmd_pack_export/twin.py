"""twin for hermes_cli/plugin_packs.py:cmd_pack_export (thin: shared runtime, cross-OS)."""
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
    PY_MODULE = "hermes_cli/plugin_packs.py"
    PY_FN = "cmd_pack_export"
    C_FN = "cmd_pack_export"

    def call(self, inp, inputs, idx=0):
        # Materialize temp home per kind; render merged
        # stderr(warnings)+stdout(YAML) like the harness's
        # dup2-merged child capture.
        import io as _io
        import json as _json
        import os as _os
        import tempfile
        from contextlib import redirect_stderr, redirect_stdout
        from pathlib import Path
        fx = _json.loads(inp)
        kind = fx.get("kind") or ""
        home = Path(tempfile.mkdtemp(prefix="wc_pack_"))
        old_home = _os.environ.get("HERMES_HOME")
        old_shome = _os.environ.get("SLERMES_HOME")
        old_cols = _os.environ.get("COLUMNS")
        _os.environ["HERMES_HOME"] = str(home)
        _os.environ.pop("SLERMES_HOME", None)
        _os.environ["COLUMNS"] = "100000"
        if kind in ("local", "provenance"):
            (home / "plugins" / "localplug").mkdir(parents=True)
            if kind == "provenance":
                (home / "plugins" / "gitplug").mkdir(parents=True)
                (home / "plugins" / ".install-metadata.json").write_text(
                    _json.dumps({"gitplug": {
                        "source": "https://github.com/owner/repo.git",
                        "revision": "ABCDEF0123456789ABCDEF0123456789ABCDEF01"}}),
                    encoding="utf-8")
        out, err = _io.StringIO(), _io.StringIO()
        code = 0
        try:
            with redirect_stdout(out), redirect_stderr(err):
                self._fn(enabled_only=False, name="my-hermes-pack")
        except SystemExit as exc:
            code = exc.code if isinstance(exc.code, int) else 1
        finally:
            if old_home is None:
                _os.environ.pop("HERMES_HOME", None)
            else:
                _os.environ["HERMES_HOME"] = old_home
            if old_shome is not None:
                _os.environ["SLERMES_HOME"] = old_shome
            if old_cols is None:
                _os.environ.pop("COLUMNS", None)
            else:
                _os.environ["COLUMNS"] = old_cols
        return "exit:%d|%s%s" % (code, err.getvalue(), out.getvalue())

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
