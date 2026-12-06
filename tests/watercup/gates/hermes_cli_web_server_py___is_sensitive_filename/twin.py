"""twin for hermes_cli/web_server.py:_is_sensitive_filename (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_routers/files.py"
    PY_FN = "_is_sensitive_filename"
    C_FN = "ws_is_sensitive_filename"

    def norm(self, c, result):
        c.valstr("true" if result else "false")


_t = _Twin()
trace = _t.trace
run = _t.run
