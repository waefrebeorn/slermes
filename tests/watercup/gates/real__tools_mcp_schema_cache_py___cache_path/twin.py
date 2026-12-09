"""twin for tools/mcp_schema_cache.py:_cache_path (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/mcp/schema_cache.py"
    PY_FN = "_cache_path"
    C_FN = "mcp_cache_path"

    def call(self, inp, inputs, idx=0):
        # Temp HERMES_HOME; render path with home normalized
        # to <HOME> and separators to / (Windows Path str uses
        # backslashes; the C port builds with /), mirroring
        # the harness.
        import os as _os
        import tempfile
        from pathlib import Path as _P
        home = _P(tempfile.mkdtemp(prefix="wc_cp_"))
        old_home = _os.environ.get("HERMES_HOME")
        old_shome = _os.environ.get("SLERMES_HOME")
        _os.environ["HERMES_HOME"] = str(home)
        _os.environ["SLERMES_HOME"] = str(home)
        try:
            p = str(self._fn())
        finally:
            if old_home is None:
                _os.environ.pop("HERMES_HOME", None)
            else:
                _os.environ["HERMES_HOME"] = old_home
            if old_shome is None:
                _os.environ.pop("SLERMES_HOME", None)
            else:
                _os.environ["SLERMES_HOME"] = old_shome
        return p.replace(str(home), "<HOME>").replace(chr(92), "/")

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
