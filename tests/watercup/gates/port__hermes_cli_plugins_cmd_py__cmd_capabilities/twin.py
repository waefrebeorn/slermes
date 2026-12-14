"""twin for hermes_cli/plugins_cmd.py:cmd_capabilities (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/plugins_cmd_capabilities.py"
    PY_FN = "cmd_capabilities"
    C_FN = "cmd_capabilities"

    def call(self, inp, inputs, idx=0):
        # Unknown-plugin arm: _fail prints to stdout (rich
        # markup stripped when captured) and sys.exit(1)s.
        # Render "exit:<code>|<stdout>" like the harness.
        import io as _io
        import json as _json
        import os as _os
        import tempfile
        from contextlib import redirect_stdout
        fx = _json.loads(inp)
        home = tempfile.mkdtemp(prefix="wc_caps_")
        old_home = _os.environ.get("HERMES_HOME")
        old_shome = _os.environ.get("SLERMES_HOME")
        old_cols = _os.environ.get("COLUMNS")
        _os.environ["HERMES_HOME"] = home
        _os.environ.pop("SLERMES_HOME", None)
        # Pin rich console width huge so the _fail message is
        # not soft-wrapped (C port prints the raw line).
        _os.environ["COLUMNS"] = "100000"
        buf = _io.StringIO()
        code = 0
        try:
            with redirect_stdout(buf):
                self._fn(fx.get("name") or None)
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
        return "exit:%d|%s" % (code, buf.getvalue())

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
