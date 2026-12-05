"""twin for hermes_cli/plugins.py:resolve_module_origin (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/plugins_manifest.py"
    PY_FN = "resolve_module_origin"
    C_FN = "resolve_module_origin"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
