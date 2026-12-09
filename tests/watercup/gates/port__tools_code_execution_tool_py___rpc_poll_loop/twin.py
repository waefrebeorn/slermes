"""twin for tools/code_execution_tool.py:_rpc_poll_loop (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/code_execution_tool.py"
    PY_FN = "_rpc_poll_loop"
    C_FN = "code_exec_rpc_poll_loop"

    def call(self, inp, inputs, idx=0):
        # Preset stop_event: Python loop exits before any env
        # access. The C port has no stop seam (single scan).
        import threading
        stop = threading.Event()
        stop.set()
        self._fn(None, "/nonexistent-wc-rpc-dir", "task1", [], [0], 1,
                 frozenset(), stop, "tok")
        return "returned"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
