"""twin for hermes_cli/plugins.py:_deliver_event (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/plugins_dispatch.py"
    PY_FN = "_deliver_event"
    C_FN = "_deliver_event"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
