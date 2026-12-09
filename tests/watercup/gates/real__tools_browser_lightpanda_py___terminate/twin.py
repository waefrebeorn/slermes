"""twin for tools/browser_lightpanda.py:_terminate (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/gateway_connections_ssh_remote.py"
    PY_FN = "_terminate"
    C_FN = "_terminate"

    def norm(self, c, result):
        c.valstr("void")


_t = _Twin()
trace = _t.trace
run = _t.run
