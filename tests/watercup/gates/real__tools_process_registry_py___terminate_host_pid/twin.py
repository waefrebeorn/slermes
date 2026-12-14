"""twin for tools/process_registry.py:_terminate_host_pid (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "terminal_backends/process_registry.py"
    PY_FN = "_terminate_host_pid"
    C_FN = "_terminate_host_pid"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
